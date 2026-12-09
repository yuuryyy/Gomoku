#pragma once

#include "Types.hpp"

class Board;

// ============================================================================
// MoveGen: chooses which moves the search should look at, and in what order.
//
// A 19x19 board has up to 361 legal moves, far too many to search 10 moves
// deep. Good moves are almost always next to existing stones, so we only keep
// cells close to them, and we give each one a quick "how interesting is it"
// score so that minimax tries the best moves first (alpha-beta prunes much
// more when the best move is searched first).
// ============================================================================

struct ScoredMove
{
    Move move;
    int  score;
};

// Writes the candidate moves for the side to move into `out` (which must hold
// CELLS entries) with their ordering score, NOT sorted. Returns how many.
// Legality (double-three) is NOT checked here because it is expensive: the
// search checks it only for the few moves it actually plays.
// Forced situations are handled here:
//   - if the opponent has a five that can still be broken, only captures;
//   - if we can make five, only the winning moves are returned;
//   - if the opponent threatens to make five, only moves that block it (or
//     capture, which may break it) are returned.
int generateMoves(const Board& b, ScoredMove* out);
