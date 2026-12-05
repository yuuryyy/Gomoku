#pragma once

#include <cstdint>
#include <utility>
#include <vector>
#include "Types.hpp"

class Board;

// Summary returned by a search, including optional diagnostics for the UI/debugging.
struct SearchInfo
{
    Move                                best;
    int                                 score = 0;
    int                                 depth = 0;
    uint64_t                            nodes = 0;
    double                              ms = 0.0;
    std::vector<std::pair<Move, int>>   rootScores;
    std::vector<Move>                   pv;
};

// Select a move for the side to move; limits are supplied by the game controller.
SearchInfo findBestMove(Board& b, int timeLimitMs, int maxDepth);
