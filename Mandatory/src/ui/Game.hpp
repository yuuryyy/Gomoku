#pragma once

#include <atomic>
#include <chrono>
#include <thread>
#include "Types.hpp"
#include "core/Board.hpp"
#include "ai/Search.hpp"

// ============================================================================
// Game: the match controller.
// Owns the board and the screen state, reads the mouse/keyboard once per
// frame, and runs the AI on a background thread so the window never freezes.
// The Renderer only READS a Game (through the const getters) to draw it.
// ============================================================================

enum class Screen { Menu, Playing, GameOver };
enum class Mode   { VsAI, Hotseat };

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
        const Board&        getBoard() const        { return _board; }
        Player              getHuman() const        { return _human; }
        Player              getWinner() const       { return _winner; }
        bool                isWinByCapture() const  { return _byCapture; }
        bool                isDraw() const          { return _draw; }
        int                 getLastMove() const     { return _lastMove; }
        int                 getHover() const        { return _hover; }
        int                 getMoveCount() const    { return _moveCount; }
        int                 getSuggestion() const   { return _suggestion; }
        bool                isThinking() const      { return _thinking; }
        bool                showDebug() const       { return _debug; }
        bool                wantsQuit() const       { return _quit; }
        const SearchInfo&   getLastSearch() const   { return _lastSearch; }
        bool                hasSearched() const     { return _searchCount > 0; }
        double              getAverageAiMs() const;
        double              getThinkingMs() const;
        bool                humanCanPlay() const;

    private:
        // Match state.
        Board       _board;
        Screen      _screen     = Screen::Menu;
        Mode        _mode       = Mode::VsAI;
        Player      _human      = Player::Black;  // human color in VsAI mode
        Player      _winner     = Player::None;
        bool        _byCapture  = false;
        bool        _draw       = false;
        bool        _quit       = false;
        bool        _debug      = true;           // show the AI reasoning panel
        int         _lastMove   = -1;
        int         _hover      = -1;             // board cell under the mouse
        int         _moveCount  = 0;
        int         _suggestion = -1;             // hotseat hint, -1 if none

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
        void    startAI(bool asSuggestion);
        void    pollAI();
        void    stopAI();
};
