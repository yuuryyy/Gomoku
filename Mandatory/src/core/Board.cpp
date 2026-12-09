#include "core/Board.hpp"
#include <random>

// ============================================================================
// Zobrist hashing
// Every (cell, color) pair gets a random 64-bit key. The hash of a position is
// the XOR of the keys of its stones, of the side to move and of both capture
// counts. Because XOR is its own inverse, placing or removing a stone is a
// single XOR, so the hash is updated in O(1) inside play()/undo().
// The search uses this hash to recognise positions it has already analysed.
// ============================================================================
namespace
{
    constexpr int MAX_CAPTURE_KEY = 32;   // captures can exceed 10 inside one move

    struct ZobristKeys
    {
        uint64_t piece[CELLS][3];
        uint64_t captures[3][MAX_CAPTURE_KEY];
        uint64_t whiteToMove;

        ZobristKeys()
        {
            std::mt19937_64 rng(0x9E3779B97F4A7C15ULL);   // fixed seed: reproducible
            for (int i = 0; i < CELLS; i++)
            {
                piece[i][0] = 0;
                piece[i][1] = rng();
                piece[i][2] = rng();
            }
            for (int p = 0; p < 3; p++)
                for (int c = 0; c < MAX_CAPTURE_KEY; c++)
                    captures[p][c] = rng();
            whiteToMove = rng();
        }
    };

    const ZobristKeys& keys()
    {
        static const ZobristKeys k;   // built once, thread-safe since C++11
        return k;
    }

    uint64_t captureKey(Player p, int count)
    {
        return keys().captures[int(p)][count < MAX_CAPTURE_KEY ? count : MAX_CAPTURE_KEY - 1];
    }
}

Board::Board()
    : _toMove(Player::Black), _captures{0, 0, 0}, _lastMove{-1, -1, -1}, _hash(0)
{
    _cells.fill(Player::None);
    _hash ^= captureKey(Player::Black, 0) ^ captureKey(Player::White, 0);
}

void Board::setCaptures(Player p, int count)
{
    _hash ^= captureKey(p, _captures[int(p)]);
    _captures[int(p)] = count;
    _hash ^= captureKey(p, count);
}

// ============================================================================
// Captures
// Playing X at idx captures in direction d when the pattern is  X O O X
// (idx, two opponent stones, then one of our stones). Only pairs can be taken:
// a single stone or three stones in a row are safe. Moving INTO a flanked
// position (O X X O created by the victim itself) captures nothing, because
// captures are only checked from the stone that was just placed.
// ============================================================================
bool Board::wouldCapture(int idx, Player p) const
{
    const Player opp = opponent(p);
    const int x = idxX(idx), y = idxY(idx);

    for (int d = 0; d < 8; d++)
    {
        const int x3 = x + 3 * DX[d], y3 = y + 3 * DY[d];
        if (!inside(x3, y3))
            continue;
        if (_cells[toIdx(x + DX[d], y + DY[d])] == opp
            && _cells[toIdx(x + 2 * DX[d], y + 2 * DY[d])] == opp
            && _cells[toIdx(x3, y3)] == p)
            return true;
    }
    return false;
}

// ============================================================================
// Free-threes and double-threes
// A free-three is a three that, if not blocked right away, becomes an OPEN
// four ( _XXXX_ ), which cannot be defended. Both  _XXX_  and  _XX_X_  qualify.
//
// To test it without a list of hand-written patterns we use the definition:
// "after placing the stone on idx, is there ONE more empty cell on this line
//  that would give an open four containing idx?"
// line[] holds the 11 cells from idx-5 to idx+5 along direction d:
//      1 = our stone, 0 = empty, -1 = opponent stone or off-board.
// ============================================================================
bool Board::isFreeThree(int idx, Player p, int d) const
{
    const int x = idxX(idx), y = idxY(idx);
    int line[11];

    for (int k = -5; k <= 5; k++)
    {
        const int nx = x + k * DX[d], ny = y + k * DY[d];
        if (!inside(nx, ny))
            line[k + 5] = -1;
        else if (_cells[toIdx(nx, ny)] == p)
            line[k + 5] = 1;
        else if (_cells[toIdx(nx, ny)] == Player::None)
            line[k + 5] = 0;
        else
            line[k + 5] = -1;
    }
    line[5] = 1;   // the stone we are about to place

    for (int e = 1; e <= 9; e++)               // candidate 4th stone
    {
        if (line[e] != 0)
            continue;
        line[e] = 1;
        // A four line[a..a+3] must contain idx (position 5) and e.
        for (int a = 2; a <= 5; a++)
        {
            if (e < a || e > a + 3)
                continue;
            if (line[a] == 1 && line[a + 1] == 1 && line[a + 2] == 1 && line[a + 3] == 1
                && line[a - 1] == 0 && line[a + 4] == 0)
            {
                line[e] = 0;
                return true;
            }
        }
        line[e] = 0;
    }
    return false;
}

bool Board::isDoubleThree(int idx, Player p) const
{
    int freeThrees = 0;
    for (int d = 0; d < 4; d++)
        if (isFreeThree(idx, p, d) && ++freeThrees >= 2)
            return true;
    return false;
}

bool Board::isLegal(Move m) const
{
    if (m.idx < 0 || m.idx >= CELLS || _cells[m.idx] != Player::None)
        return false;
    // The subject allows a double-three when it is created by a capture.
    return !isDoubleThree(m.idx, _toMove) || wouldCapture(m.idx, _toMove);
}

// ============================================================================
// Alignments
// ============================================================================

// Number of consecutive p stones starting next to idx and going in direction d.
int Board::countDirection(int idx, Player p, int d) const
{
    int x = idxX(idx) + DX[d], y = idxY(idx) + DY[d], n = 0;
    while (inside(x, y) && _cells[toIdx(x, y)] == p)
    {
        n++;
        x += DX[d];
        y += DY[d];
    }
    return n;
}

bool Board::lineOfFiveThrough(int idx, Player p) const
{
    for (int d = 0; d < 4; d++)
        if (1 + countDirection(idx, p, d) + countDirection(idx, p, d + 4) >= WIN_LENGTH)
            return true;
    return false;
}

// A five can only be created by the stone that was just placed, and the game is
// decided before the same player moves again. So any five on the board always
// goes through its owner's last move: checking that one stone is enough.
// (Rare exception: that stone was captured from the end of a 6+ line. Then we
// fall back to a full scan.)
bool Board::hasFive(Player p) const
{
    const int last = _lastMove[int(p)];
    if (last < 0)
        return false;
    if (_cells[last] == p)
        return lineOfFiveThrough(last, p);
    return anyFive(p);
}

// Full scan, only used in the rare "can this five be broken" check.
bool Board::anyFive(Player p) const
{
    for (int i = 0; i < CELLS; i++)
        if (_cells[i] == p && lineOfFiveThrough(i, p))
            return true;
    return false;
}

// Endgame capture: owner has a five, the opponent is to move. The five does not
// win yet if the opponent has a capture that either breaks the line or brings
// the opponent to 10 captured stones (win by capture). We simply try every
// capturing move on a copy of the board and look at the result.
bool Board::canBreakFive(Player owner) const
{
    const Player breaker = opponent(owner);
    for (int i = 0; i < CELLS; i++)
    {
        if (_cells[i] != Player::None || !wouldCapture(i, breaker))
            continue;
        Board copy = *this;
        copy._toMove = breaker;
        copy.play(Move{int16_t(i)});
        if (copy.getCaptures(breaker) >= WIN_CAPTURES || !copy.anyFive(owner))
            return true;
    }
    return false;
}

// Called after every move. "mover" just played, "next" is to move.
//   1. 10 captured stones win immediately.
//   2. If "next" still has a five, "mover" had one turn to break it and did
//      not: the five wins.
//   3. If "mover" has just made a five, it wins unless "next" can break it
//      (or win by capture) on this turn. Otherwise the game goes on.
Player Board::winner() const
{
    const Player next = _toMove, mover = opponent(next);

    if (_captures[int(mover)] >= WIN_CAPTURES)
        return mover;
    if (_captures[int(next)] >= WIN_CAPTURES)
        return next;
    if (hasFive(next))
        return next;
    if (hasFive(mover) && !canBreakFive(mover))
        return mover;
    return Player::None;
}

// ============================================================================
// play / undo
// ============================================================================
UndoInfo Board::play(Move m)
{
    const Player me = _toMove, opp = opponent(me);
    const ZobristKeys& z = keys();
    UndoInfo u;
    u.move = m;
    u.prevLastMove = _lastMove[int(me)];

    _cells[m.idx] = me;
    _hash ^= z.piece[m.idx][int(me)];
    _lastMove[int(me)] = m.idx;

    // Look for  me O O me  in all 8 directions and remove each flanked pair.
    const int x = idxX(m.idx), y = idxY(m.idx);
    for (int d = 0; d < 8; d++)
    {
        const int x3 = x + 3 * DX[d], y3 = y + 3 * DY[d];
        if (!inside(x3, y3))
            continue;
        const int a = toIdx(x + DX[d], y + DY[d]);
        const int b = toIdx(x + 2 * DX[d], y + 2 * DY[d]);
        if (_cells[a] == opp && _cells[b] == opp && _cells[toIdx(x3, y3)] == me)
        {
            _cells[a] = Player::None;
            _cells[b] = Player::None;
            _hash ^= z.piece[a][int(opp)] ^ z.piece[b][int(opp)];
            u.captured[u.capturedCount++] = int16_t(a);
            u.captured[u.capturedCount++] = int16_t(b);
        }
    }
    if (u.capturedCount > 0)
        setCaptures(me, _captures[int(me)] + u.capturedCount);

    _toMove = opp;
    _hash ^= z.whiteToMove;
    return u;
}

void Board::undo(const UndoInfo& u)
{
    const Player me = _cells[u.move.idx], opp = opponent(me);
    const ZobristKeys& z = keys();

    for (int k = 0; k < u.capturedCount; k++)
    {
        _cells[u.captured[k]] = opp;
        _hash ^= z.piece[u.captured[k]][int(opp)];
    }
    if (u.capturedCount > 0)
        setCaptures(me, _captures[int(me)] - u.capturedCount);

    _cells[u.move.idx] = Player::None;
    _hash ^= z.piece[u.move.idx][int(me)];
    _lastMove[int(me)] = u.prevLastMove;

    _toMove = me;
    _hash ^= z.whiteToMove;
}
