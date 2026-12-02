#pragma once

#include "Types.hpp"

class Board;

// Planned heuristic interface: score a position from one player's perspective.
class Evaluator {
public:
    int evaluate(const Board& b, Player me) const;
    // Large sentinel score intended for terminal winning/losing positions.
    static constexpr int WIN = 1'000'000;
};
