#pragma once

#include <array>
#include "Types.hpp"

class Board {
public:
    Board();

    Player at(int idx) const        { return cells_[idx]; }
    Player toMove() const           { return toMove_; }
    int captures(Player p) const    { return captures_[int(p)]; }
    uint64_t hash() const           { return 0; }
    bool isLegal(Move m) const;
    UndoInfo play(Move m);
    void undo(const UndoInfo& u);
    Player winner() const;

private:
    std::array<Player, CELLS> cells_;
    Player toMove_;
    int captures_[3];
};
