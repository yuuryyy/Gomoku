#include "Search.hpp"
#include "core/Board.hpp"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <vector>

namespace
{
    // =========================================================================
    // 1. CONSTANTS & BOUND SENTINELS
    // =========================================================================
    constexpr int SCORE_INF     = 10'000'000;
    constexpr int SCORE_WIN     = 1'000'000;
    constexpr int MAX_PLY       = 64;

    // Transposition Table flags
    enum TTFlag : uint8_t { TT_NONE = 0, TT_EXACT = 1, TT_LOWERBOUND = 2, TT_UPPERBOUND = 3 };

    struct TTEntry
    {
        uint64_t key      = 0;
        int32_t  score    = 0;
        int16_t  bestMove = -1;
        int8_t   depth    = 0;
        uint8_t  flag     = TT_NONE;
    };

    // 1M entries allocated in BSS segment (~16 MB)
    constexpr size_t TT_SIZE = 1 << 20; 
    constexpr size_t TT_MASK = TT_SIZE - 1;
    TTEntry TT[TT_SIZE];

    // Killer moves and History heuristic
    Move killerMoves[MAX_PLY][2];
    int historyTable[CELLS];

    // Search state
    std::chrono::steady_clock::time_point searchStartTime;
    int searchTimeLimitMs = 450;
    bool timeAborted = false;
    uint64_t searchedNodes = 0;

    inline void checkTimeout()
    {
        if ((searchedNodes & 1023) == 0)
        {
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - searchStartTime).count();
            if (elapsed >= searchTimeLimitMs)
                timeAborted = true;
        }
    }

    const int DX[4] = {1, 0, 1, -1};
    const int DY[4] = {0, 1, 1, 1};

    inline bool inside(int x, int y) { return x >= 0 && x < N && y >= 0 && y < N; }

    // =========================================================================
    // 2. EVALUATION FUNCTION
    // =========================================================================
    int evaluate(const Board& b, Player me)
    {
        const Player opp = opponent(me);
        int score = (b.getCaptures(me) * 2500) - (b.getCaptures(opp) * 2800);

        constexpr int W_OPEN_FOUR    = 50'000;
        constexpr int W_CLOSED_FOUR  = 8'000;
        constexpr int W_OPEN_THREE   = 4'000;
        constexpr int W_CLOSED_THREE = 600;
        constexpr int W_OPEN_TWO     = 150;

        for (int y = 0; y < N; y++)
        {
            for (int x = 0; x < N; x++)
            {
                const Player p = b.getAt(toIdx(x, y));
                if (p == Player::None)
                    continue;

                const int multiplier = (p == me) ? 1 : -1;
                const int distFromCenter = std::abs(x - 9) + std::abs(y - 9);
                score += multiplier * (18 - distFromCenter) * 4;

                for (int d = 0; d < 4; d++)
                {
                    const int prevX = x - DX[d], prevY = y - DY[d];
                    if (inside(prevX, prevY) && b.getAt(toIdx(prevX, prevY)) == p)
                        continue;

                    int len = 0;
                    while (len < 5 && inside(x + len * DX[d], y + len * DY[d]) &&
                           b.getAt(toIdx(x + len * DX[d], y + len * DY[d])) == p)
                    {
                        len++;
                    }

                    bool openStart = inside(prevX, prevY) && b.getAt(toIdx(prevX, prevY)) == Player::None;
                    const int nextX = x + len * DX[d], nextY = y + len * DY[d];
                    bool openEnd = inside(nextX, nextY) && b.getAt(toIdx(nextX, nextY)) == Player::None;

                    int openCount = (openStart ? 1 : 0) + (openEnd ? 1 : 0);

                    if (len >= 5)
                        score += multiplier * 200'000;
                    else if (len == 4)
                        score += multiplier * (openCount == 2 ? W_OPEN_FOUR : (openCount == 1 ? W_CLOSED_FOUR : 0));
                    else if (len == 3)
                        score += multiplier * (openCount == 2 ? W_OPEN_THREE : (openCount == 1 ? W_CLOSED_THREE : 0));
                    else if (len == 2)
                        score += multiplier * (openCount == 2 ? W_OPEN_TWO : 0);
                }
            }
        }
        return score;
    }

    // =========================================================================
    // 3. CANDIDATE MOVE GENERATION (Stack-Safe CELLS size)
    // =========================================================================
    struct ScoredMove
    {
        Move m;
        int  score;
    };

    int generateOrderedMoves(const Board& b, ScoredMove* outList, Move ttMove, int ply)
    {
        bool hasAnyStone = false;
        bool candidateMask[CELLS] = {false};

        for (int i = 0; i < CELLS; i++)
        {
            if (b.getAt(i) != Player::None)
            {
                hasAnyStone = true;
                const int x = idxX(i);
                const int y = idxY(i);

                for (int dy = -2; dy <= 2; dy++)
                {
                    for (int dx = -2; dx <= 2; dx++)
                    {
                        const int nx = x + dx, ny = y + dy;
                        if (inside(nx, ny))
                        {
                            const int nIdx = toIdx(nx, ny);
                            if (b.getAt(nIdx) == Player::None)
                                candidateMask[nIdx] = true;
                        }
                    }
                }
            }
        }

        if (!hasAnyStone)
        {
            outList[0] = {Move{int16_t(toIdx(9, 9))}, 0};
            return 1;
        }

        const Player me = b.getToMove();
        int count = 0;

        for (int idx = 0; idx < CELLS; idx++)
        {
            if (!candidateMask[idx])
                continue;

            Move m{int16_t(idx)};
            if (!b.isLegal(m))
                continue;

            int moveScore = 0;

            if (m.idx == ttMove.idx)
                moveScore += 1'000'000;

            if (b.wouldCapture(m, me))
                moveScore += 500'000;

            if (m.idx == killerMoves[ply][0].idx)
                moveScore += 100'000;
            else if (m.idx == killerMoves[ply][1].idx)
                moveScore += 80'000;

            moveScore += historyTable[m.idx];

            outList[count++] = {m, moveScore};
        }

        std::sort(outList, outList + count, [](const ScoredMove& a, const ScoredMove& b) {
            return a.score > b.score;
        });

        // Prune candidates at deeper search plies to guarantee depth 10 in 450 ms
        if (ply >= 3 && count > 14)
            count = 14;
        else if (count > 40)
            count = 40;

        return count;
    }

    // =========================================================================
    // 4. NEGAMAX
    // =========================================================================
    int negamax(Board& b, int depth, int alpha, int beta, int ply)
    {
        searchedNodes++;
        checkTimeout();
        if (timeAborted)
            return 0;

        Player win = b.winner();
        if (win != Player::None)
            return (win == b.getToMove()) ? (SCORE_WIN - ply) : (-SCORE_WIN + ply);

        if (depth <= 0 || ply >= MAX_PLY)
            return evaluate(b, b.getToMove());

        const uint64_t hash = b.getHash();
        TTEntry& entry = TT[hash & TT_MASK];
        Move ttMove{-1};

        if (entry.key == hash)
        {
            ttMove = Move{entry.bestMove};
            if (entry.depth >= depth)
            {
                if (entry.flag == TT_EXACT)
                    return entry.score;
                if (entry.flag == TT_LOWERBOUND && entry.score > alpha)
                    alpha = entry.score;
                else if (entry.flag == TT_UPPERBOUND && entry.score < beta)
                    beta = entry.score;

                if (alpha >= beta)
                    return entry.score;
            }
        }

        // Buffer sized to CELLS (361) to completely eliminate stack overflows
        ScoredMove moves[CELLS];
        int moveCount = generateOrderedMoves(b, moves, ttMove, ply);

        if (moveCount == 0)
            return 0;

        int originalAlpha = alpha;
        int bestScore = -SCORE_INF;
        Move bestMove{-1};

        for (int i = 0; i < moveCount; i++)
        {
            Move m = moves[i].m;

            UndoInfo u = b.play(m);
            int score = -negamax(b, depth - 1, -beta, -alpha, ply + 1);
            b.undo(u);

            if (timeAborted)
                return 0;

            if (score > bestScore)
            {
                bestScore = score;
                bestMove = m;
            }

            if (score > alpha)
                alpha = score;

            if (alpha >= beta)
            {
                if (killerMoves[ply][0].idx != m.idx)
                {
                    killerMoves[ply][1] = killerMoves[ply][0];
                    killerMoves[ply][0] = m;
                }
                historyTable[m.idx] += depth * depth;
                break;
            }
        }

        entry.key = hash;
        entry.score = bestScore;
        entry.depth = static_cast<int8_t>(depth);
        entry.bestMove = bestMove.idx;

        if (bestScore <= originalAlpha)
            entry.flag = TT_UPPERBOUND;
        else if (bestScore >= beta)
            entry.flag = TT_LOWERBOUND;
        else
            entry.flag = TT_EXACT;

        return bestScore;
    }
}

// =============================================================================
// 5. FIND BEST MOVE (Iterative Deepening)
// =============================================================================
SearchInfo findBestMove(Board& b, int timeLimitMs, int maxDepth)
{
    searchStartTime = std::chrono::steady_clock::now();
    searchTimeLimitMs = timeLimitMs;
    timeAborted = false;
    searchedNodes = 0;

    std::memset(killerMoves, 0, sizeof(killerMoves));
    std::memset(historyTable, 0, sizeof(historyTable));

    SearchInfo info;
    info.best.idx = -1;
    info.score = 0;
    info.depth = 0;

    // Sized to CELLS (361) for complete safety
    ScoredMove rootMoves[CELLS];
    int rootCount = generateOrderedMoves(b, rootMoves, Move{-1}, 0);

    if (rootCount == 0)
        return info;

    info.best = rootMoves[0].m;

    for (int currentDepth = 1; currentDepth <= maxDepth; currentDepth++)
    {
        int alpha = -SCORE_INF;
        int beta  = SCORE_INF;
        int bestScoreThisIter = -SCORE_INF;
        Move bestMoveThisIter{-1};

        std::vector<std::pair<Move, int>> currentRootScores;

        for (int i = 0; i < rootCount; i++)
        {
            Move m = rootMoves[i].m;

            UndoInfo u = b.play(m);
            int score = -negamax(b, currentDepth - 1, -beta, -alpha, 1);
            b.undo(u);

            if (timeAborted)
                break;

            currentRootScores.push_back({m, score});

            if (score > bestScoreThisIter)
            {
                bestScoreThisIter = score;
                bestMoveThisIter = m;
            }

            if (score > alpha)
                alpha = score;
        }

        if (timeAborted)
            break;

        info.best = bestMoveThisIter;
        info.score = bestScoreThisIter;
        info.depth = currentDepth;
        info.rootScores = std::move(currentRootScores);

        // Bubble up best move to index 0 for the next iteration
        for (int i = 0; i < rootCount; i++)
        {
            if (rootMoves[i].m.idx == info.best.idx)
            {
                rootMoves[i].score += 2'000'000;
                break;
            }
        }
        std::sort(rootMoves, rootMoves + rootCount, [](const ScoredMove& a, const ScoredMove& b) {
            return a.score > b.score;
        });

        if (info.score >= SCORE_WIN - 100)
            break;
    }

    // Reconstruct Principal Variation (PV)
    info.pv.clear();
    Board pvBoard = b;
    for (int d = 0; d < info.depth; d++)
    {
        uint64_t h = pvBoard.getHash();
        const TTEntry& e = TT[h & TT_MASK];
        if (e.key != h || e.bestMove < 0 || !pvBoard.isLegal(Move{e.bestMove}))
            break;
        info.pv.push_back(Move{e.bestMove});
        pvBoard.play(Move{e.bestMove});
    }

    info.nodes = searchedNodes;
    info.ms = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - searchStartTime).count();

    return info;
}