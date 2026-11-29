#include "core/Board.hpp"

namespace {
const int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1};
const int DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};

bool inside(int x, int y) { return x >= 0 && x < N && y >= 0 && y < N; }
}

Board::Board() : toMove_(Player::Black), captures_{0, 0, 0} {
    cells_.fill(Player::None);
}

bool Board::isLegal(Move m) const {
    return m.idx >= 0 && m.idx < CELLS && cells_[m.idx] == Player::None;
}


UndoInfo Board::play(Move m) {
    UndoInfo u{};
    u.m = m;
    const Player me = toMove_, opp = opponent(me);
    cells_[m.idx] = me;

    const int x = idxX(m.idx), y = idxY(m.idx);
    int k = 0;
    for (int d = 0; d < 8; d++) {
        const int x3 = x + 3 * DX[d], y3 = y + 3 * DY[d];
        if (!inside(x3, y3))
            continue;
        const int a = toIdx(x + DX[d], y + DY[d]);
        const int b = toIdx(x + 2 * DX[d], y + 2 * DY[d]);
        if (cells_[a] == opp && cells_[b] == opp && cells_[toIdx(x3, y3)] == me) {
            cells_[a] = cells_[b] = Player::None;
            u.capturedMask |= uint8_t(1u << d);
            u.capturedIdx[k++] = int16_t(a);
            u.capturedIdx[k++] = int16_t(b);
            captures_[int(me)] += 2;
        }
    }
    toMove_ = opp;
    return u;
}

void Board::undo(const UndoInfo& u) {
    const Player me = cells_[u.m.idx], opp = opponent(me);
    int k = 0;
    for (int d = 0; d < 8; d++) {
        if (u.capturedMask & (1u << d)) {
            cells_[u.capturedIdx[k++]] = opp;
            cells_[u.capturedIdx[k++]] = opp;
            captures_[int(me)] -= 2;
        }
    }
    cells_[u.m.idx] = Player::None;
    toMove_ = me;
}

Player Board::winner() const {
    for (Player p : {Player::Black, Player::White})
        if (captures_[int(p)] >= WIN_CAPTURES)
            return p;

    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
            const Player p = cells_[toIdx(x, y)];
            if (p == Player::None)
                continue;
            for (int d = 0; d < 4; d++) {
                int n = 1;
                while (n < WIN_LENGTH && inside(x + n * DX[d], y + n * DY[d])
                       && cells_[toIdx(x + n * DX[d], y + n * DY[d])] == p)
                    n++;
                if (n >= WIN_LENGTH)
                    return p;
            }
        }
    return Player::None;
}
