#include "ai/Search.hpp"
#include "core/Board.hpp"
#include <chrono>
#include <random>

SearchInfo findBestMove(Board& b, int, int) {
    const auto start = std::chrono::steady_clock::now();
    SearchInfo info;

    std::vector<int> near, any;
    for (int i = 0; i < CELLS; i++) {
        if (!b.isLegal(Move{int16_t(i)}))
            continue;
        any.push_back(i);
        const int x = idxX(i), y = idxY(i);
        bool touches = false;
        for (int dy = -1; dy <= 1 && !touches; dy++)
            for (int dx = -1; dx <= 1 && !touches; dx++) {
                const int nx = x + dx, ny = y + dy;
                if (nx >= 0 && nx < N && ny >= 0 && ny < N && b.at(toIdx(nx, ny)) != Player::None)
                    touches = true;
            }
        if (touches)
            near.push_back(i);
    }

    static std::mt19937 rng(std::random_device{}());
    if (!near.empty())
        info.best.idx = int16_t(near[std::uniform_int_distribution<size_t>(0, near.size() - 1)(rng)]);
    else if (b.isLegal(Move{int16_t(toIdx(N / 2, N / 2))}))
        info.best.idx = int16_t(toIdx(N / 2, N / 2));
    else if (!any.empty())
        info.best.idx = int16_t(any.front());

    info.nodes = any.size();
    info.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    return info;
}
