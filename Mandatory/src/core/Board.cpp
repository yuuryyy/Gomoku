#include "core/Board.hpp"
#include <algorithm>
#include <random>

namespace
{
    // Direction vectors around a placed stone; opposite directions are both checked
    // because a capture can be made on either side of the move.
    const int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1};
    const int DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};

    // Keep directional scans from converting off-board coordinates to indexes.
    bool inside(int x, int y)
    {
        return x >= 0 && x < N && y >= 0 && y < N;
    }

    // Deterministic Zobrist random keys
    uint64_t ZOBRIST_PIECES[CELLS][3];
    uint64_t ZOBRIST_TURN;
    bool zobristInitialized = false;

    void initZobrist()
    {
        if (zobristInitialized)
            return;
        std::mt19937_64 rng(42424242ULL);
        for (int i = 0; i < CELLS; i++)
        {
            ZOBRIST_PIECES[i][0] = 0;            // Player::None
            ZOBRIST_PIECES[i][1] = rng();        // Player::Black
            ZOBRIST_PIECES[i][2] = rng();        // Player::White
        }
        ZOBRIST_TURN = rng();
        zobristInitialized = true;
    }
}

Board::Board(): _cells{}, _toMove(Player::Black), _captures{}, _hash(0)
{
    initZobrist();
    _cells.fill(Player::None);
}

const std::array<Player, CELLS>& Board::getCells() const {
    return _cells;
}

void Board::setCells(const std::array<Player, CELLS>& cells) {
    _cells = cells;
}

//get a player at a specific index
Player Board::getAt(int idx) const
{
    return _cells[idx];
}

void Board::setAt(int idx, Player player) {
    _cells[idx] = player;
}

Player Board::getToMove() const {
    return _toMove;
}

void Board::setToMove(Player player) {
    _toMove = player;
}

const std::array<int, 3>& Board::getCaptures() const {
    return _captures;
}

int Board::getCaptures(Player player) const {
    return getCaptures()[int(player)];
}

void Board::setCaptures(const std::array<int, 3>& captures) {
    _captures = captures;
}

void Board::setCaptures(Player player, int count) {
    _captures[int(player)] = count;
}

uint64_t Board::getHash() const {
    return _hash;
}

void Board::setHash(uint64_t hash) {
    _hash = hash;
}

// Implementation for checking if a move would result in a capture
bool Board::wouldCapture(Move m, Player p) const
{
    const Player opp = opponent(p);
    const int x = idxX(m.idx);
    const int y = idxY(m.idx);

    for (int d = 0; d < 8; d++)
    {
        const int x3 = x + 3 * DX[d];
        const int y3 = y + 3 * DY[d];
        if (!inside(x3, y3))
            continue;

        const int a = toIdx(x + DX[d], y + DY[d]);
        const int b = toIdx(x + 2 * DX[d], y + 2 * DY[d]);

        if (_cells[a] == opp && _cells[b] == opp && _cells[toIdx(x3, y3)] == p)
            return true;
    }
    return false;
}

// Implementation for checking free-three condition
bool Board::isFreeThree(int idx, Player p, int d) const
{
    const int x = idxX(idx);
    const int y = idxY(idx);
    
    int line[9];
    for (int k = -4; k <= 4; k++)
    {
        const int nx = x + k * DX[d];
        const int ny = y + k * DY[d];
        const int pos = k + 4;

        if (!inside(nx, ny))
            line[pos] = -1;
        else if (_cells[toIdx(nx, ny)] == p)
            line[pos] = 1;
        else if (_cells[toIdx(nx, ny)] == Player::None)
            line[pos] = 0;
        else
            line[pos] = -1;
    }

    static const int pat1[5] = {0, 1, 1, 1, 0};
    static const int pat2[6] = {0, 1, 1, 0, 1, 0};
    static const int pat3[6] = {0, 1, 0, 1, 1, 0};

    line[4] = 1;
    for (int s = 0; s <= 3; s++)
    {
        if (std::equal(line + s, line + s + 5, pat1))
            return true;
        if (s != 1 && std::equal(line + s, line + s + 6, pat2))
            return true;
        if (s != 2 && std::equal(line + s, line + s + 6, pat3))
            return true;
    }

    return false;
}

// Implementation for checking double-three condition
bool Board::isDoubleThree(Move m, Player p) const
{
    int count = 0;
    for (int d = 0; d < 4; d++)
    {
        if (isFreeThree(m.idx, p, d))
            count++;

        if (count >= 2)
            return true;
    }
    return false;
}

// Implementation for checking if a move is legal
bool Board::isLegal(Move m) const
{
    return (m.idx >= 0 && m.idx < CELLS && getAt(m.idx) == Player::None) 
        && (!isDoubleThree(m, _toMove) || wouldCapture(m, _toMove));
}

bool Board::canBreakFive(int startx, int starty, int d, int len, Player opp) const
{
    const Player p = opponent(opp);

    // checking for 10 captures break
    if (_captures[int(opp)] >= 8)
    {
        for (int idx = 0; idx < CELLS; idx++)
        {
            if (_cells[idx] == Player::None && wouldCapture(Move{int16_t(idx)}, opp))
                return true;
        }
    }

    for (int k = 0; k < len; k++)
    {
        const int sx = startx + k * DX[d];
        const int sy = starty + k * DY[d];

        for (int d2 = 0; d2 < 8; d2++)
        {
            const int mxA   = sx - DX[d2],     myA   = sy - DY[d2];
            const int p2xA  = sx + DX[d2],     p2yA  = sy + DY[d2];
            const int oppxA = sx + 2 * DX[d2], oppyA = sy + 2 * DY[d2];

            if (inside(mxA, myA) && inside(oppxA, oppyA))
            {
                if (_cells[toIdx(mxA, myA)] == Player::None &&
                    _cells[toIdx(p2xA, p2yA)] == p &&
                    _cells[toIdx(oppxA, oppyA)] == opp)
                {
                    return true; 
                }
            }

            const int mxB   = sx - 2 * DX[d2], myB   = sy - 2 * DY[d2];
            const int p1xB  = sx - DX[d2],     p1yB  = sy - DY[d2];
            const int oppxB = sx + DX[d2],     oppyB = sy + DY[d2];

            if (inside(mxB, myB) && inside(oppxB, oppyB))
            {
                if (_cells[toIdx(mxB, myB)] == Player::None &&
                    _cells[toIdx(p1xB, p1yB)] == p &&
                    _cells[toIdx(oppxB, oppyB)] == opp)
                {
                    return true;
                }
            }
        }
    }

    return false;
}

// Implementation for determining the winner of the game
Player Board::winner() const
{
    for (Player p : {Player::Black, Player::White})
    {
        if (getCaptures(p) >= WIN_CAPTURES)
            return p;
    }

    for (int y = 0; y < N; y++)
    {
        for (int x = 0; x < N; x++)
        {
            const Player p = getAt(toIdx(x, y));
            if (p == Player::None)
                continue;

            for (int d = 0; d < 4; d++)
            {
                int n = 1;
                while (n < WIN_LENGTH && inside(x + n * DX[d], y + n * DY[d])
                       && getAt(toIdx(x + n * DX[d], y + n * DY[d])) == p)
                {
                    n++;
                }

                if (n >= WIN_LENGTH)
                {
                    const Player opp = opponent(p);
                    if (_toMove == opp && canBreakFive(x, y, d, n, opp))
                        return Player::None;
                    else
                        return p;
                }
            }
        }
    }
    return Player::None;
}

UndoInfo Board::play(Move m)
{
    UndoInfo u{};
    u.m = m;
    const Player me = _toMove, opp = opponent(me);
    setAt(m.idx, me);
    _hash ^= ZOBRIST_PIECES[m.idx][int(me)];

    const int x = idxX(m.idx), y = idxY(m.idx);
    int k = 0;
    // Look for [new stone, opponent, opponent, friendly anchor] in each direction.
    for (int d = 0; d < 8; d++)
    {
        const int x3 = x + 3 * DX[d];
        const int y3 = y + 3 * DY[d];

        if (!inside(x3, y3))
            continue;

        const int a = toIdx(x + DX[d], y + DY[d]);
        const int b = toIdx(x + 2 * DX[d], y + 2 * DY[d]);

        // A matching pair is removed and recorded so this move can be undone.
        if (getAt(a) == opp && getAt(b) == opp && getAt(toIdx(x3, y3)) == me)
        {
            setAt(a, Player::None);
            setAt(b, Player::None);
            _hash ^= ZOBRIST_PIECES[a][int(opp)];
            _hash ^= ZOBRIST_PIECES[b][int(opp)];
            u.capturedMask |= uint8_t(1u << d);
            u.capturedIdx[k++] = int16_t(a);
            u.capturedIdx[k++] = int16_t(b);
            setCaptures(me, getCaptures(me) + 2);
        }
    }
    setToMove(opp);
    _hash ^= ZOBRIST_TURN;
    return u;
}

void Board::undo(const UndoInfo& u)
{
    const Player me = getAt(u.m.idx), opp = opponent(me);
    int k = 0;
    for (int d = 0; d < 8; d++)
    {
        if (u.capturedMask & (1u << d))
        {
            const int a = u.capturedIdx[k++];
            const int b = u.capturedIdx[k++];
            setAt(a, opp);
            setAt(b, opp);
            _hash ^= ZOBRIST_PIECES[a][int(opp)];
            _hash ^= ZOBRIST_PIECES[b][int(opp)];
            setCaptures(me, getCaptures(me) - 2);
        }
    }
    setAt(u.m.idx, Player::None);
    _hash ^= ZOBRIST_PIECES[u.m.idx][int(me)];
    setToMove(me);
    _hash ^= ZOBRIST_TURN;
}