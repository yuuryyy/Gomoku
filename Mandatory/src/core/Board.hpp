#pragma once

#include <array>
#include "Types.hpp"

// ============================================================================
// Board
// Holds a Gomoku position and enforces every rule of the subject:
//   - alignment of 5 or more stones wins,
//   - capture of pairs (X O O X), 10 captured stones win,
//   - endgame capture: a five only wins if the opponent cannot break it,
//   - no double-three (unless the move captures).
// The AI plays and undoes millions of moves, so play()/undo() are cheap and
// a Zobrist hash of the position is updated incrementally.
// ============================================================================
class Board
{
    public:
        Board();

        // ---- Read-only state -------------------------------------------------
        Player      getAt(int idx) const        { return _cells[idx]; }
        Player      getToMove() const           { return _toMove; }
        int         getCaptures(Player p) const { return _captures[int(p)]; }   // stones captured BY p
        uint64_t    getHash() const             { return _hash; }
        int         getLastMove(Player p) const { return _lastMove[int(p)]; }

        // ---- Rules -----------------------------------------------------------
        // A move is legal if the cell is empty and it is not a forbidden
        // double-three (a double-three that captures a pair is allowed).
        bool        isLegal(Move m) const;

        // True if player p playing on idx would capture at least one pair.
        bool        wouldCapture(int idx, Player p) const;

        // True if player p playing on idx would create two free-threes at once.
        bool        isDoubleThree(int idx, Player p) const;

        // True if p has 5+ stones in a row passing through its last move.
        bool        hasFive(Player p) const;

        // Returns the winner of the position, or Player::None if the game goes on.
        Player      winner() const;

        // ---- Moves -----------------------------------------------------------
        // Places a stone for the side to move, removes captured pairs and
        // switches turns. Returns what undo() needs to take the move back.
        UndoInfo    play(Move m);
        void        undo(const UndoInfo& u);

    private:
        std::array<Player, CELLS>   _cells;
        Player                      _toMove;
        std::array<int, 3>          _captures;   // indexed by Player
        std::array<int16_t, 3>      _lastMove;   // last stone placed by each player
        uint64_t                    _hash;

        int     countDirection(int idx, Player p, int d) const;
        bool    lineOfFiveThrough(int idx, Player p) const;
        bool    anyFive(Player p) const;
        bool    isFreeThree(int idx, Player p, int d) const;
        bool    canBreakFive(Player owner) const;
        void    setCaptures(Player p, int count);
};
