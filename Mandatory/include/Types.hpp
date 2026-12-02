#pragma once

#include <cstdint>

// Identifies the contents of a board cell and the two players.
enum class Player : uint8_t
{
    None = 0,
    Black = 1,
    White = 2
};

constexpr int N = 19;                 // Number of intersections along one board edge.
constexpr int CELLS = N * N;          // Total intersections stored in the flat board array.
constexpr int WIN_LENGTH = 5;         // Minimum contiguous stones for an alignment win.
constexpr int WIN_CAPTURES = 10;      // Captured stones required for a capture win.

// A move stores a cell's flattened array index; -1 represents no move.
struct Move
{
    int16_t idx = -1;
};

// Information needed to reverse a move, including every captured cell.
struct UndoInfo
{
    Move m;
    // Bit d is set when the move captured a pair in direction d.
    uint8_t capturedMask;
    // At most eight directional pairs can be captured: two indexes per pair.
    int16_t capturedIdx[16];
};

// Returns the other color, leaving None unchanged.
inline Player opponent(Player p)
{
    return p == Player::Black ? Player::White : p == Player::White ? Player::Black : Player::None;
}

// Convert between 2D board coordinates and the row-major flat cell index.
inline int toIdx(int x, int y) { return y * N + x; }
inline int idxX(int idx) { return idx % N; }
inline int idxY(int idx) { return idx / N; }
