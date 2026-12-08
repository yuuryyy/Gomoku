#pragma once

#include <cstdint>
#include <utility>
#include <vector>
#include "Types.hpp"

class Board;

// Summary returned by the search engine to communicate diagnostics with UI & debug panel
struct SearchInfo
{
    Move                              best;         // The chosen best move
    int                               score = 0;    // Evaluation score from AI perspective
    int                               depth = 0;    // Maximum completed depth reached
    uint64_t                          nodes = 0;    // Total board positions evaluated
    double                            ms = 0.0;     // Time spent searching in milliseconds
    std::vector<std::pair<Move, int>> rootScores;   // Candidate moves and their scores for heatmap
    std::vector<Move>                 pv;           // Principal Variation (line of best play)
};

// Main entry point called by Game worker thread:
// Searches iteratively until maxDepth is reached or timeLimitMs expires.
SearchInfo findBestMove(Board& b, int timeLimitMs, int maxDepth);