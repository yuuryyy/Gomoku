#pragma once

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>
#include "Types.hpp"
#include "core/Board.hpp"
#include "ai/Search.hpp"

// ============================================================================
// Game: the match controller.
// Owns the board and the screen state, reads the mouse/keyboard once per
// frame, and runs the AI on a background thread so the window never freezes.
// The Renderer only READS a Game (through the const getters) to draw it.
// ============================================================================

enum class Screen     { Menu, Playing, GameOver };
enum class Mode       { VsAI, Hotseat };
enum class Difficulty { Easy, Medium, Hard };            // bonus: AI strength

// Bonus: starting conditions chosen in the menu.
//   Standard  no constraint.
//   Pro       Black's 1st stone in the center, Black's 2nd stone at least
//             3 intersections away from the center.
//   LongPro   same, at least 4 intersections away.
//   Swap      the first player (the "opener") places 3 stones (Black, White,
//             Black), then the second player chooses which color to play.
enum class Opening    { Standard, Pro, LongPro, Swap };

class Game
{
    public:
        Game();
        ~Game();
        Game(const Game&) = delete;
        Game& operator=(const Game&) = delete;

        // Called once per frame by main(): input, AI results, state changes.
        void                update();

        // ---- Read-only state for the Renderer ---------------------------------
        Screen              getScreen() const       { return _screen; }
        Mode                getMode() const         { return _mode; }
        Difficulty          getDifficulty() const   { return _difficulty; }
        Opening             getOpening() const      { return _opening; }
        const Board&        getBoard() const        { return _board; }
        Player              getHuman() const        { return _human; }
        Player              getHumanChoice() const  { return _humanChoice; }
        Player              getWinner() const       { return _winner; }
        bool                isWinByCapture() const  { return _byCapture; }
        bool                isDraw() const          { return _draw; }
        bool                isSwapped() const       { return _swapped; }
        int                 getHover() const        { return _hover; }
        int                 getSuggestion() const   { return _suggestion; }
        int                 getHintLimit() const;   // per player and game, -1 = unlimited
        int                 hintsLeft() const;      // for the player to move, -1 = unlimited
        bool                isThinking() const      { return _thinking; }
        bool                isFindingHint() const   { return _thinking && _resultIsSuggestion; }
        bool                showDebug() const       { return _debug; }
        bool                wantsQuit() const       { return _quit; }
        const SearchInfo&   getLastSearch() const   { return _lastSearch; }
        bool                hasSearched() const     { return _searchCount > 0; }
        int                 getMoveCount() const    { return int(_history.size()); }
        int                 getLastMove() const;
        double              getAverageAiMs() const;
        double              getThinkingMs() const;
        bool                humanCanPlay() const;
        bool                humanChoosesColor() const;
        bool                canPlayAt(int idx) const;
        const char*         openingHint() const;

    private:
        // Settings chosen in the menu.
        Mode        _mode        = Mode::VsAI;
        Difficulty  _difficulty  = Difficulty::Hard;
        Opening     _opening     = Opening::Standard;
        Player      _humanChoice = Player::Black;  // color picked in the menu
        int         _hintOption  = 0;              // index in HINT_LIMITS (Game.cpp)

        // Match state.
        Board                   _board;
        std::vector<UndoInfo>   _history;          // every move played, for undo
        Screen      _screen     = Screen::Menu;
        Player      _human      = Player::Black;   // human color in VsAI mode
        Player      _winner     = Player::None;
        bool        _byCapture  = false;
        bool        _draw       = false;
        bool        _choosing   = false;           // Swap: waiting for the color choice
        bool        _swapped    = false;           // Swap: second player took Black
        bool        _quit       = false;
        bool        _debug      = true;            // show the AI reasoning panel
        int         _hover      = -1;              // board cell under the mouse
        int         _suggestion = -1;              // hint shown on the board, -1 if none
        int         _hintsUsed[3] = {};            // hints asked, per Player value

        // AI statistics shown in the panel.
        SearchInfo  _lastSearch;
        int         _searchCount = 0;
        double      _totalAiMs   = 0.0;

        // Background search. The worker thread only touches its own copy of
        // the board and _result; it raises _ready when _result is complete.
        std::thread                             _worker;
        std::atomic<bool>                       _ready{false};
        std::atomic<bool>                       _cancel{false};
        bool                                    _thinking = false;
        bool                                    _resultIsSuggestion = false;
        SearchInfo                              _result;
        std::chrono::steady_clock::time_point   _started;

        void    handleMenu();
        void    handlePlaying();
        void    handleGameOver();
        void    startGame(Mode mode);
        void    playMove(int idx);
        void    undoMove();

        // Opening rules.
        bool    inSwapOpening() const;
        bool    aiToAct() const;
        int     openingAIMove() const;
        void    chooseColor(bool secondTakesBlack);
        void    aiChooseColor();

        // Background AI.
        void    startAI(bool asSuggestion);
        void    pollAI();
        void    stopAI();
};
