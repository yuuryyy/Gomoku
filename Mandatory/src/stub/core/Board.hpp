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
        std::array<int, 3>          _captures;
        // Reserved for search caching; currently initialized but not maintained.
        uint64_t                    _hash;

    public:
        Board();

        const std::array<Player, CELLS>& getCells() const;
        void setCells(const std::array<Player, CELLS>& cells);
        Player getAt(int idx) const;
        void setAt(int idx, Player player);
        Player getToMove() const;
        void setToMove(Player player);
        const std::array<int, 3>& getCaptures() const;
        int getCaptures(Player player) const;
        void setCaptures(const std::array<int, 3>& captures);
        void setCaptures(Player player, int count);
        uint64_t getHash() const;
        void setHash(uint64_t hash);
        // play() returns a delta that undo() can use to restore the prior position.
        bool isLegal(Move m) const;
        UndoInfo play(Move m);
        void undo(const UndoInfo& u);
        Player winner() const;

};
