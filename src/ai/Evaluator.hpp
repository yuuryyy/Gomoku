#pragma once

#include "Types.hpp"

class Board;

class Evaluator {
public:
    int evaluate(const Board& b, Player me) const;
    static constexpr int WIN = 1'000'000;
};
