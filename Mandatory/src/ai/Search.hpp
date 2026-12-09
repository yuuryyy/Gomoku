#pragma once

#include <atomic>
#include <cstdint>
#include <utility>
#include <vector>
#include "Types.hpp"

class Board;

// ============================================================================
// Search: the Min-Max AI (negamax form, with alpha-beta pruning).
// ============================================================================

// Everything the search reports back. The UI shows it in the debug panel so
// we can see how the AI "thinks".
struct SearchInfo
{
    Move                              best;          // move chosen by the AI
    int                               score = 0;     // its score, from the AI's point of view
    int                               depth = 0;     // deepest fully completed search depth
    uint64_t                          nodes = 0;     // number of positions visited
    double                            ms    = 0.0;   // time spent, in milliseconds
    std::vector<std::pair<Move, int>> rootScores;    // every root move tried and its score
    std::vector<Move>                 pv;            // principal variation: expected best line
};

// Finds the best move for the side to move in `b`.
// Searches depth 1, 2, 3 ... up to maxDepth (iterative deepening) and stops
// early if timeLimitMs is reached or *cancel becomes true. The board is used
// as a scratch pad (moves are played and undone) and is restored on return.
SearchInfo findBestMove(Board& b, int timeLimitMs, int maxDepth,
                        const std::atomic<bool>* cancel = nullptr);
