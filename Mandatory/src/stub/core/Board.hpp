#pragma once

#include <array>
#include "Types.hpp"

// Stores the position and rules state required by gameplay and search.
class Board
{
    private:
        // Board cells use the shared row-major index from Types.hpp.
        std::array<Player, CELLS>   _cells;
        Player                      _toMove;
        // Counts captured stones, so each captured pair adds two.
        int                         _captures[3];
        // Reserved for search caching; currently initialized but not maintained.
        uint64_t                    _hash;

    public:
        Board();

        // Read-only accessors let rendering and search inspect the position.
        Player at(int idx) const        { return _cells[idx]; }
        Player toMove() const           { return _toMove; }
        int captures(Player p) const    { return _captures[int(p)]; }
        uint64_t hash() const           { return _hash; }
        // play() returns a delta that undo() can use to restore the prior position.
        bool isLegal(Move m) const;
        UndoInfo play(Move m);
        void undo(const UndoInfo& u);
        Player winner() const;

};
