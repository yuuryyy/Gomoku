#pragma once

#include <cstdint>
#include <utility>
#include <vector>
#include "Types.hpp"

class Board;

struct SearchInfo {
    Move best;
    int score = 0, depth = 0;
    uint64_t nodes = 0;
    double ms = 0.0;
    std::vector<std::pair<Move, int>> rootScores;
    std::vector<Move> pv;
};

SearchInfo findBestMove(Board& b, int timeLimitMs, int maxDepth);
