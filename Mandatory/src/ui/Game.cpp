#include "ui/Game.hpp"
#include "ui/Renderer.hpp"
#include "raylib.h"

namespace
{
    // Search limits. The subject asks for depth >= 10 and < 0.5 s per move on
    // average; the time limit is a safety net, depth 10 is normally reached
    // well before it.
    constexpr int AI_TIME_LIMIT_MS = 450;
    constexpr int AI_MAX_DEPTH     = 10;

    bool clicked(Rectangle r)
    {
        return IsMouseButtonPressed(MOUSE_BUTTON_LEFT)
            && CheckCollisionPointRec(GetMousePosition(), r);
    }

    // True if the side to move has at least one legal move left.
    bool hasLegalMove(const Board& b)
    {
        for (int i = 0; i < CELLS; i++)
            if (b.isLegal(Move{int16_t(i)}))
                return true;
        return false;
    }

    // First legal cell: only used if the AI ever returned an unusable move.
    int firstLegalMove(const Board& b)
    {
        for (int i = 0; i < CELLS; i++)
            if (b.isLegal(Move{int16_t(i)}))
                return i;
        return -1;
    }
}

Game::Game() = default;

Game::~Game()
{
    stopAI();
}

// ============================================================================
// Frame update
// ============================================================================
void Game::update()
{
    pollAI();                                        // 1. collect a finished search
    _hover = Renderer::cellAt(GetMousePosition());   // 2. cell under the mouse

    if (IsKeyPressed(KEY_D))
        _debug = !_debug;

    switch (_screen)                                 // 3. input for this screen
    {
        case Screen::Menu:     handleMenu();     break;
        case Screen::Playing:  handlePlaying();  break;
        case Screen::GameOver: handleGameOver(); break;
    }

    // 4. Against the AI: start thinking as soon as it is the AI's turn.
    if (_screen == Screen::Playing && _mode == Mode::VsAI
        && !_thinking && _board.getToMove() != _human)
        startAI(false);
}

void Game::handleMenu()
{
    // Button indexes match the order in which Renderer draws the menu.
    if (clicked(layout::menuButton(0)))
        startGame(Mode::VsAI);
    else if (clicked(layout::menuButton(1)))
        _human = opponent(_human);
    else if (clicked(layout::menuButton(2)))
        startGame(Mode::Hotseat);
    else if (clicked(layout::menuButton(3)) || IsKeyPressed(KEY_ESCAPE))
        _quit = true;
}

void Game::handlePlaying()
{
    if (IsKeyPressed(KEY_ESCAPE) || clicked(layout::panelButton(2)))
    {
        stopAI();
        _screen = Screen::Menu;
        return;
    }
    if (IsKeyPressed(KEY_R) || clicked(layout::panelButton(1)))
    {
        startGame(_mode);
        return;
    }
    // Hotseat only: ask the AI for a suggestion (it is shown, not played).
    if (_mode == Mode::Hotseat && humanCanPlay()
        && (IsKeyPressed(KEY_S) || clicked(layout::panelButton(0))))
    {
        startAI(true);
        return;
    }
    if (humanCanPlay() && _hover >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)
        && _board.isLegal(Move{int16_t(_hover)}))
        playMove(_hover);
}

void Game::handleGameOver()
{
    if (IsKeyPressed(KEY_R) || clicked(layout::panelButton(1)))
        startGame(_mode);
    else if (IsKeyPressed(KEY_ESCAPE) || clicked(layout::panelButton(2)))
        _screen = Screen::Menu;
}

// ============================================================================
// Match state
// ============================================================================
void Game::startGame(Mode mode)
{
    stopAI();   // never let an old search finish on the new board
    _board      = Board();
    _mode       = mode;
    _screen     = Screen::Playing;
    _winner     = Player::None;
    _byCapture  = false;
    _draw       = false;
    _lastMove   = -1;
    _suggestion = -1;
    _moveCount  = 0;
    _lastSearch = SearchInfo();
    _searchCount = 0;
    _totalAiMs   = 0.0;
}

// Plays a (legal) move and checks whether the game is over.
void Game::playMove(int idx)
{
    _board.play(Move{int16_t(idx)});
    _lastMove = idx;
    _suggestion = -1;
    _moveCount++;

    _winner = _board.winner();
    if (_winner != Player::None)
    {
        _byCapture = _board.getCaptures(_winner) >= WIN_CAPTURES;
        _screen = Screen::GameOver;
    }
    else if (!hasLegalMove(_board))
    {
        _draw = true;
        _screen = Screen::GameOver;
    }
}

bool Game::humanCanPlay() const
{
    if (_screen != Screen::Playing || _thinking)
        return false;
    return _mode == Mode::Hotseat || _board.getToMove() == _human;
}

// ============================================================================
// Background AI
// ============================================================================
void Game::startAI(bool asSuggestion)
{
    if (_thinking)
        return;
    _thinking = true;
    _resultIsSuggestion = asSuggestion;
    _ready = false;
    _cancel = false;
    _started = std::chrono::steady_clock::now();

    // The worker gets its own copy of the board: the UI thread can keep
    // reading _board while the AI plays and undoes moves on the copy.
    auto job = [this, copy = _board]() mutable
    {
        SearchInfo info;
        try
        {
            info = findBestMove(copy, AI_TIME_LIMIT_MS, AI_MAX_DEPTH, &_cancel);
        }
        catch (...)
        {
            info.best.idx = -1;   // pollAI() falls back to any legal move
        }
        _result = info;
        _ready = true;            // publish: _result is complete
    };

    try
    {
        _worker = std::thread(job);
    }
    catch (...)
    {
        job();                    // no thread available: search on this thread
    }
}

// Called every frame: if the worker has finished, use its result.
void Game::pollAI()
{
    if (!_thinking || !_ready)
        return;
    if (_worker.joinable())
        _worker.join();
    _thinking = false;

    _lastSearch = _result;
    _lastSearch.ms = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - _started).count();
    _searchCount++;
    _totalAiMs += _lastSearch.ms;

    // Never trust a move blindly: check it against the real board.
    int idx = _result.best.idx;
    if (!_board.isLegal(Move{int16_t(idx)}))
        idx = firstLegalMove(_board);
    if (idx < 0 || _screen != Screen::Playing)
        return;

    if (_resultIsSuggestion)
        _suggestion = idx;
    else
        playMove(idx);
}

// Cancels a running search and waits for the thread to end.
void Game::stopAI()
{
    _cancel = true;
    if (_worker.joinable())
        _worker.join();
    _thinking = false;
    _ready = false;
}

double Game::getThinkingMs() const
{
    if (!_thinking)
        return 0.0;
    return std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - _started).count();
}

double Game::getAverageAiMs() const
{
    return _searchCount > 0 ? _totalAiMs / _searchCount : 0.0;
}
