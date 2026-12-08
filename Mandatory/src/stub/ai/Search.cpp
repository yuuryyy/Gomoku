#include "ai/Search.hpp"
#include "core/Board.hpp"
#include <chrono>
#include <random>

SearchInfo findBestMove(Board& b, int timeLimitMs, int maxDepth)
{
    (void)timeLimitMs; // Silences unused parameter warning
    (void)maxDepth;  
    const auto      start = std::chrono::steady_clock::now();
    SearchInfo      info;

    //collect empty cells next to existing stones
    std::vector<int> near;
    
    //collects legal empty celles
    std::vector<int> any;

    //scanning cells
    for (int i = 0; i < CELLS; i++)
    {
        //skipping illegal cells
        if (!b.isLegal(Move{int16_t(i)}))
            continue;

        any.push_back(i);//store legal move

        //converting cell index to x,y coordinates
        const int x = idxX(i);
        const int y = idxY(i);
        bool touches = false;

        // Search the eight surrounding cells; nearby moves are more relevant early on.
        for (int dy = -1; dy <= 1 && !touches; dy++)
        {
            for (int dx = -1; dx <= 1 && !touches; dx++)
            {
                const int nx = x + dx, ny = y + dy;
    
                if (nx >= 0 && nx < N && ny >= 0 && ny < N
                    && b.getAt(toIdx(nx, ny)) != Player::None)
                    touches = true;
            }
            if (touches)
                near.push_back(i);
        }
    }

    // This is a placeholder, not a strategic search: choose a random nearby move.
    static std::mt19937 rng(std::random_device{}());

    //randomly select a move from the nearby moves, if any; otherwise prefer the center, then any legal move.
    if (!near.empty())
        info.best.idx = int16_t(near[std::uniform_int_distribution<size_t>(0, near.size() - 1)(rng)]);
    // Prefer the center for the opening move; otherwise use any remaining legal cell.
    else if (b.isLegal(Move{int16_t(toIdx(N / 2, N / 2))}))
        info.best.idx = int16_t(toIdx(N / 2, N / 2));
    else if (!any.empty())
        info.best.idx = int16_t(any.front());

    info.nodes = any.size();
    // Report wall-clock time for the UI; time/depth arguments are not used by this stub.
    info.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    return info;
}
