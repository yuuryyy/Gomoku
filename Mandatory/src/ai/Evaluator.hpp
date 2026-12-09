#pragma once

#include "Types.hpp"

class Board;

// ============================================================================
// Evaluator: the heuristic.
// Gives a score to a position that is NOT finished, seen from player `me`:
//   > 0  : good for me,   < 0 : good for the opponent.
// Minimax calls it on the leaves of the game tree (when the depth runs out).
// ============================================================================
namespace Evaluator
{
    // Score of a won game. Real wins found by the search are WIN - ply,
    // so every heuristic score must stay far below this value.
    constexpr int WIN = 1'000'000;

    // "Win next move / cannot be stopped" score, below WIN but above any
    // normal pattern score.
    constexpr int FORCED_WIN = WIN / 2;

    int evaluate(const Board& b, Player me);
}
