#pragma once

#include <array>
#include "Types.hpp"

// Stores the position and rules state required by gameplay and search.
class Board
{
    private:
        std::array<Player, CELLS>   _cells;
        Player                      _toMove;
        std::array<int, 3>          _captures;
        uint64_t                    _hash;

        // Internal helpers for move legality and winner detection.
        bool    isFreeThree(int idx, Player p, int d) const;
        bool    isDoubleThree(Move m, Player p) const;
        bool    canBreakFive(int startx,  int starty, int d, int len, Player opp) const;
        
        public:
        
        Board();
        Board(const Board& other) = default;
        Board& operator=(const Board& other) = default;
        ~Board() = default;
        
        
        // Accessors and mutators for the board state.
        bool                                wouldCapture(Move m, Player p) const;
        const std::array<Player, CELLS>&    getCells() const;
        void                                setCells(const std::array<Player, CELLS>& cells);
        Player                              getAt(int idx) const;
        void                                setAt(int idx, Player player);
        Player                              getToMove() const;
        void                                setToMove(Player player);
        const std::array<int, 3>&           getCaptures() const;
        int                                 getCaptures(Player player) const;
        void                                setCaptures(const std::array<int, 3>& captures);
        void                                setCaptures(Player player, int count);
        uint64_t                            getHash() const;
        void                                setHash(uint64_t hash);

        // Core Engine API
        void                                undo(const UndoInfo& u);
        bool                                isLegal(Move m) const;
        Player                              winner() const;
        UndoInfo                            play(Move m);

};
