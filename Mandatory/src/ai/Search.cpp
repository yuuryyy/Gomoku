#include "ai/Search.hpp"
#include "ai/Evaluator.hpp"
#include "ai/MoveGen.hpp"
#include "core/Board.hpp"
#include <algorithm>
#include <chrono>

// ============================================================================
// The algorithm, in short
//
// MINIMAX: the AI imagines every move, then every answer of the opponent, then
// every answer to that, ... down to a fixed depth. At the bottom it scores the
// position with the heuristic. Going back up, each player picks the move that
// is best FOR THEM: the AI takes the maximum, the opponent the minimum.
//
// NEGAMAX is the same thing written once: a score good for one player is the
// opposite for the other (score(me) = -score(opponent)), so every level
// maximises  -negamax(child)  and we need a single function.
//
// ALPHA-BETA: alpha = score I am already sure to get, beta = score the
// opponent will never let me exceed. As soon as a move reaches beta, the
// opponent would never allow this position, so the remaining moves are not
// searched (a "cut-off"). It returns exactly the minimax result but visits
// far fewer positions, especially if the best moves are tried first.
//
// Speed-ups used to reach depth 10 in under half a second:
//   - candidate moves only near existing stones, ordered by MoveGen's score,
//     and only the best BEAM[ply] of them are searched (beam search);
//   - iterative deepening: search depth 1, 2, ... 10, each iteration reusing
//     what the previous one learned (best moves first);
//   - transposition table: a big hash table (key = Zobrist hash) remembering
//     positions already searched, reached through different move orders;
//   - principal variation search: after the first move, the others are only
//     tested with a cheap zero-width window (see searchChild);
//   - killer moves / history: moves that caused cut-offs elsewhere are tried
//     early.
// ============================================================================
namespace
{
    using Clock = std::chrono::steady_clock;

    constexpr int INF        = 10'000'000;
    constexpr int WIN        = Evaluator::WIN;
    constexpr int MAX_PLY    = 64;
    constexpr int MATE_BOUND = WIN - 1000;   // scores above this are real wins

    // Number of moves searched at each ply (distance from the root).
    // Wide near the root where mistakes are costly, narrow deep in the tree.
    // Forced moves (wins, blocks of a four) are always kept by MoveGen, so a
    // narrow beam deep in the tree still sees every immediate threat.
    int beamWidth(int ply)
    {
        static const int BEAM[] = {8, 6, 5, 4, 4, 3, 3, 3, 2, 2};
        return ply < 10 ? BEAM[ply] : 2;
    }

    // ---- Transposition table ------------------------------------------------
    enum class Bound : uint8_t { None, Exact, Lower, Upper };

    struct TTEntry
    {
        uint64_t key      = 0;
        int32_t  score    = 0;
        int16_t  bestMove = -1;
        int8_t   depth    = -1;
        Bound    bound    = Bound::None;
    };

    constexpr size_t TT_SIZE = size_t(1) << 20;   // 1M entries, 16 MB
    TTEntry          g_table[TT_SIZE];               // static storage: no allocation, cannot fail

    // A win found at ply p is stored relative to the stored node, so that the
    // same position reached at another ply gives the right distance to win.
    int scoreToTT(int s, int ply)
    {
        return s > MATE_BOUND ? s + ply : s < -MATE_BOUND ? s - ply : s;
    }

    int scoreFromTT(int s, int ply)
    {
        return s > MATE_BOUND ? s - ply : s < -MATE_BOUND ? s + ply : s;
    }

    // ---- The searcher -------------------------------------------------------
    class Searcher
    {
        public:
            Searcher(int timeLimitMs, const std::atomic<bool>* cancel)
                : _start(Clock::now()), _limitMs(timeLimitMs), _cancel(cancel) {}

            SearchInfo run(Board& b, int maxDepth);

        private:
            Clock::time_point           _start;
            int                         _limitMs;
            const std::atomic<bool>*    _cancel;
            bool                        _aborted = false;
            uint64_t                    _nodes = 0;
            Move                        _killers[MAX_PLY][2];
            int                         _history[CELLS] = {};

            double  elapsedMs() const;
            bool    shouldStop();
            int     orderedMoves(const Board& b, ScoredMove* moves, int ttMove, int ply) const;
            int     negamax(Board& b, int depth, int alpha, int beta, int ply);
            int     searchChild(Board& b, bool first, int depth, int alpha, int beta, int ply);
            void    rememberCutoff(Move m, int depth, int ply);
    };

    double Searcher::elapsedMs() const
    {
        return std::chrono::duration<double, std::milli>(Clock::now() - _start).count();
    }

    // Checked every 1024 nodes (reading the clock is not free).
    bool Searcher::shouldStop()
    {
        if (!_aborted && (_nodes & 1023) == 0)
            _aborted = elapsedMs() >= _limitMs || (_cancel && _cancel->load());
        return _aborted;
    }

    // MoveGen's candidates + bonuses from the search's own memory, sorted
    // best first and cut to the beam width.
    int Searcher::orderedMoves(const Board& b, ScoredMove* moves, int ttMove, int ply) const
    {
        int count = generateMoves(b, moves);
        for (int i = 0; i < count; i++)
        {
            const int idx = moves[i].move.idx;
            if (idx == ttMove)
                moves[i].score += INF;                    // best move from the TT first
            else if (ply < MAX_PLY && (idx == _killers[ply][0].idx || idx == _killers[ply][1].idx))
                moves[i].score += 4'000;
            moves[i].score += std::min(_history[idx], 2'000);
        }
        std::sort(moves, moves + count,
                  [](const ScoredMove& a, const ScoredMove& c) { return a.score > c.score; });

        // Keep the first beamWidth(ply) LEGAL moves (double-threes are skipped).
        const int width = beamWidth(ply);
        int kept = 0;
        for (int i = 0; i < count && kept < width; i++)
            if (b.isLegal(moves[i].move))
                moves[kept++] = moves[i];
        return kept;
    }

    void Searcher::rememberCutoff(Move m, int depth, int ply)
    {
        if (ply < MAX_PLY && _killers[ply][0].idx != m.idx)
        {
            _killers[ply][1] = _killers[ply][0];
            _killers[ply][0] = m;
        }
        _history[m.idx] += depth * depth;
    }

    // Score of a child position (the move is already played on b), from the
    // point of view of the player who played it.
    //
    // Principal Variation Search: the first move (the one we expect to be
    // best) is searched with the full window. For the others we only ask the
    // cheap question "is it better than alpha?" with a zero-width window
    // [alpha, alpha + 1]. Most of the time the answer is no and we save a lot
    // of work; if the answer is yes, we search that move again normally.
    int Searcher::searchChild(Board& b, bool first, int depth, int alpha, int beta, int ply)
    {
        if (first)
            return -negamax(b, depth, -beta, -alpha, ply);
        int score = -negamax(b, depth, -alpha - 1, -alpha, ply);
        if (score > alpha && score < beta && !_aborted)
            score = -negamax(b, depth, -beta, -alpha, ply);
        return score;
    }

    // Returns the score of the position for the side to move.
    int Searcher::negamax(Board& b, int depth, int alpha, int beta, int ply)
    {
        _nodes++;
        if (shouldStop())
            return 0;   // the result is thrown away anyway

        // 1. Finished game: a quicker win is better (WIN - ply).
        const Player w = b.winner();
        if (w != Player::None)
            return w == b.getToMove() ? WIN - ply : -(WIN - ply);

        // 2. Leaf: ask the heuristic.
        if (depth <= 0 || ply >= MAX_PLY)
            return Evaluator::evaluate(b, b.getToMove());

        // 3. Transposition table: maybe this position was already searched.
        const uint64_t hash = b.getHash();
        TTEntry& entry = g_table[hash & (TT_SIZE - 1)];
        int ttMove = -1;
        if (entry.key == hash)
        {
            ttMove = entry.bestMove;
            if (entry.depth >= depth)
            {
                const int s = scoreFromTT(entry.score, ply);
                if (entry.bound == Bound::Exact)
                    return s;
                if (entry.bound == Bound::Lower && s >= beta)
                    return s;
                if (entry.bound == Bound::Upper && s <= alpha)
                    return s;
            }
        }

        // 4. Try the candidate moves, best first.
        ScoredMove moves[CELLS];
        const int count = orderedMoves(b, moves, ttMove, ply);
        if (count == 0)
            return 0;   // no legal move: draw

        const int alphaOrig = alpha;
        int best = -INF;
        Move bestMove;
        for (int i = 0; i < count; i++)
        {
            const Move m = moves[i].move;
            const UndoInfo u = b.play(m);
            const int score = searchChild(b, i == 0, depth - 1, alpha, beta, ply + 1);
            b.undo(u);
            if (_aborted)
                return 0;

            if (score > best)
            {
                best = score;
                bestMove = m;
            }
            if (score > alpha)
                alpha = score;
            if (alpha >= beta)
            {
                rememberCutoff(m, depth, ply);   // beta cut-off: opponent avoids this line
                break;
            }
        }

        // 5. Store the result. If it failed low/high it is only a bound.
        entry.key      = hash;
        entry.score    = scoreToTT(best, ply);
        entry.depth    = int8_t(depth);
        entry.bestMove = bestMove.idx;
        entry.bound    = best <= alphaOrig ? Bound::Upper
                       : best >= beta      ? Bound::Lower
                                           : Bound::Exact;
        return best;
    }

    // Iterative deepening at the root.
    SearchInfo Searcher::run(Board& b, int maxDepth)
    {
        SearchInfo info;
        ScoredMove rootMoves[CELLS];
        int rootCount = orderedMoves(b, rootMoves, -1, 0);
        if (rootCount == 0)
            return info;                          // no legal move at all
        info.best = rootMoves[0].move;            // safe answer if time runs out at once

        for (int depth = 1; depth <= maxDepth; depth++)
        {
            int alpha = -INF;
            int bestScore = -INF;
            Move bestMove;
            std::vector<std::pair<Move, int>> scores;

            for (int i = 0; i < rootCount; i++)
            {
                const UndoInfo u = b.play(rootMoves[i].move);
                const int score = searchChild(b, i == 0, depth - 1, alpha, INF, 1);
                b.undo(u);
                if (_aborted)
                    break;

                scores.push_back({rootMoves[i].move, score});
                rootMoves[i].score = score;
                if (score > bestScore)
                {
                    bestScore = score;
                    bestMove = rootMoves[i].move;
                }
                alpha = std::max(alpha, score);
            }
            if (_aborted)
                break;   // keep the result of the last COMPLETE depth

            info.best = bestMove;
            info.score = bestScore;
            info.depth = depth;
            info.rootScores = std::move(scores);

            // Next iteration: best moves of this one first.
            std::stable_sort(rootMoves, rootMoves + rootCount,
                             [](const ScoredMove& a, const ScoredMove& c) { return a.score > c.score; });

            // A forced win or loss was found: deeper search changes nothing.
            if (bestScore > MATE_BOUND || bestScore < -MATE_BOUND)
                break;
        }

        // Principal variation: follow the best moves stored in the table.
        Board line = b;
        info.pv.push_back(info.best);
        line.play(info.best);
        for (int k = 1; k < info.depth && line.winner() == Player::None; k++)
        {
            const TTEntry& e = g_table[line.getHash() & (TT_SIZE - 1)];
            if (e.key != line.getHash() || !line.isLegal(Move{e.bestMove}))
                break;
            info.pv.push_back(Move{e.bestMove});
            line.play(Move{e.bestMove});
        }

        info.nodes = _nodes;
        info.ms = elapsedMs();
        return info;
    }
}

SearchInfo findBestMove(Board& b, int timeLimitMs, int maxDepth, const std::atomic<bool>* cancel)
{
    Searcher searcher(timeLimitMs, cancel);
    return searcher.run(b, maxDepth);
}
