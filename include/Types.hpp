#pragma once

#include <cstdint>

enum class Player : uint8_t { None = 0, Black = 1, White = 2 };

constexpr int N = 19;
constexpr int CELLS = N * N;
constexpr int WIN_LENGTH = 5;
constexpr int WIN_CAPTURES = 10;

struct Move { int16_t idx = -1; };

struct UndoInfo {
    Move m;
    uint8_t capturedMask;
    int16_t capturedIdx[16];
};

inline Player opponent(Player p) {
    return p == Player::Black ? Player::White
         : p == Player::White ? Player::Black : Player::None;
}

inline int toIdx(int x, int y) { return y * N + x; }
inline int idxX(int idx) { return idx % N; }
inline int idxY(int idx) { return idx / N; }
