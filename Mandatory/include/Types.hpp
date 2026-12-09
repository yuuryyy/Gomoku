#pragma once

#include <cstdint>

// ============================================================================
// Types.hpp
// Small definitions shared by every module (board, AI and user interface).
// ============================================================================

// Content of a board intersection, and also the identity of a player.
// The numeric values are used as array indexes (captures[1] = Black, ...).
enum class Player : uint8_t
{
    None  = 0,
    Black = 1,
    White = 2
};

constexpr int N            = 19;      // Intersections along one edge of the goban.
constexpr int CELLS        = N * N;   // Total intersections (stored in a flat array).
constexpr int WIN_LENGTH   = 5;       // Stones in a row needed to win (5 or more).
constexpr int WIN_CAPTURES = 10;      // Captured stones needed to win (= 5 pairs).

// The 8 directions around an intersection.
// Directions 0..3 are the four line axes (horizontal, two diagonals, vertical);
// direction d + 4 is always the exact opposite of direction d.
constexpr int DX[8] = {1, 1, 0, -1, -1, -1,  0,  1};
constexpr int DY[8] = {0, 1, 1,  1,  0, -1, -1, -1};

// A move is just the flat index of the intersection where the stone is placed.
// idx == -1 means "no move".
struct Move
{
    int16_t idx = -1;
};

// Everything Board::undo() needs to restore the position before a move.
struct UndoInfo
{
    Move    move;              // The stone that was placed.
    int16_t prevLastMove = -1; // The mover's previous "last move" (see Board).
    uint8_t capturedCount = 0; // Number of captured stones (always even).
    int16_t captured[16];      // Captured cells: at most 8 directions x 2 stones.
};

// Returns the other player (None stays None).
inline Player opponent(Player p)
{
    if (p == Player::Black)
        return Player::White;
    if (p == Player::White)
        return Player::Black;
    return Player::None;
}

// Conversions between (x, y) coordinates and the flat index: idx = y * N + x.
inline int toIdx(int x, int y) { return y * N + x; }
inline int idxX(int idx)       { return idx % N; }
inline int idxY(int idx)       { return idx / N; }

// True when (x, y) is on the board.
inline bool inside(int x, int y) { return x >= 0 && x < N && y >= 0 && y < N; }
