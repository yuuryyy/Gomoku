#include "ui/Game.hpp"
#include "ui/Renderer.hpp"
#include "raylib.h"


namespace {

    // Search limits passed to the AI implementation; the current stub ignores them.
    constexpr int AI_TIME_MS = 450;
    constexpr int AI_MAX_DEPTH = 10;

    // Shared click test for rectangular menu and panel controls.
    bool clicked(Rectangle r) {
        return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), r);
    }

    // Find a legal fallback in case the AI returns an invalid move.
    int anyLegal(const Board& b) {
        for (int i = 0; i < CELLS; i++)
        if (b.isLegal(Move{int16_t(i)}))
        return i;
        return -1;
    }
    
}

Game::Game(): screen_(Screen::Menu), mode_(Mode::VsAI), human_(Player::Black), winner_(Player::None), byCapture_(false), draw_(false), quit_(false), last_(-1), hover_(-1), moves_(0), suggestion_(-1), aiMs_(-1.0), thinking_(false), ready_(false), resultIsSuggestion_(false)
{    
}

void Game::startGame(Mode m)
{
    // Join any old search before replacing the board it was based on.
    waitForAI();
    board_ = Board();
    mode_ = m;
    screen_ = Screen::Playing;
    winner_ = Player::None;
    byCapture_ = draw_ = false;
    last_ = suggestion_ = -1;
    moves_ = 0;
    aiMs_ = -1.0;
}

void Game::playMove(int idx)
{
    // Board::play advances the turn and applies any captures for this move.
    board_.play(Move{int16_t(idx)});
    last_ = idx;
    suggestion_ = -1;
    moves_++;

    winner_ = board_.winner();
    if (winner_ != Player::None) {
        byCapture_ = board_.captures(winner_) >= WIN_CAPTURES;
        screen_ = Screen::GameOver;
    } else if (anyLegal(board_) < 0) {
        // No empty legal cell remains and neither player has already won.
        draw_ = true;
        screen_ = Screen::GameOver;
    }
}
void Game::handleMenu()
{
    // Button indexes correspond to the menuButton positions drawn by Renderer.
    if (clicked(layout::menuButton(0)))
        startGame(Mode::VsAI);
    else if (clicked(layout::menuButton(1)))
        human_ = opponent(human_);
    else if (clicked(layout::menuButton(2)))
        startGame(Mode::Hotseat);
    else if (clicked(layout::menuButton(3)) || IsKeyPressed(KEY_ESCAPE))
        quit_ = true;
}

void Game::handlePlaying()
{
    // Navigation and restart take precedence over moves and suggestions.
    if (IsKeyPressed(KEY_ESCAPE) || clicked(layout::panelButton(2))) {
        waitForAI();
        screen_ = Screen::Menu;
        return;
    }
    if (IsKeyPressed(KEY_R) || clicked(layout::panelButton(1))) {
        startGame(mode_);
        return;
    }
    if (mode_ == Mode::Hotseat && humanCanPlay()
        && (IsKeyPressed(KEY_S) || clicked(layout::panelButton(0)))) {
        startAI(true);
        return;
    }
    if (humanCanPlay() && hover_ >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)
        && board_.isLegal(Move{int16_t(hover_)}))
        playMove(hover_);
}

void Game::handleGameOver()
{
    // A finished match can be replayed in the same mode or exited to the menu.
    if (IsKeyPressed(KEY_R) || clicked(layout::panelButton(1)))
        startGame(mode_);
    else if (IsKeyPressed(KEY_ESCAPE) || clicked(layout::panelButton(2)))
        screen_ = Screen::Menu;
}


void Game::startAI(bool asSuggestion)
{
    if (thinking_)
        return;
    resultIsSuggestion_ = asSuggestion;
    ready_ = false;
    thinking_ = true;
    started_ = std::chrono::steady_clock::now();

    // Search a snapshot: only the main thread is allowed to mutate board_.
    Board copy = board_;
    auto job = [this, copy]() mutable {
        SearchInfo info;
        try {
            const auto t0 = std::chrono::steady_clock::now();
            info = findBestMove(copy, AI_TIME_MS, AI_MAX_DEPTH);
            info.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        } catch (...) {
            // pollAI will try a legal fallback if the search cannot provide a move.
            info.best.idx = -1;
        }
        result_ = info;
        ready_ = true;
    };

    try {
        worker_ = std::thread(job);
    } catch (...) {
        // If thread creation fails, run the same job synchronously.
        job();
    }
}

void Game::pollAI()
{
    if (!thinking_ || !ready_)
        return;
    if (worker_.joinable())
        worker_.join();
    thinking_ = false;
    aiMs_ = result_.ms;

    int idx = result_.best.idx;
    // Never trust a search result without checking it against the current board.
    if (!board_.isLegal(Move{int16_t(idx)}))
        idx = anyLegal(board_);
    if (idx < 0 || screen_ != Screen::Playing)
        return;

    if (resultIsSuggestion_)
        suggestion_ = idx;
    else
        playMove(idx);
}

void Game::waitForAI()
{
    // Joining guarantees the worker no longer references this Game before teardown/reset.
    if (worker_.joinable())
        worker_.join();
    thinking_ = false;
    ready_ = false;
}




double Game::thinkingMs() const
{
    if (!thinking_)
        return 0.0;
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started_).count();
}

bool Game::humanCanPlay() const
{
    // Prevent input while searching or when the AI owns the current turn.
    if (screen_ != Screen::Playing || thinking_)
        return false;
    return mode_ == Mode::Hotseat || board_.toMove() == human_;
}

void Game::update()
{
    // Consume a completed search before handling this frame's user input.
    pollAI();
    hover_ = Renderer::cellAt(GetMousePosition());

    switch (screen_) {
        case Screen::Menu:     handleMenu(); break;
        case Screen::Playing:  handlePlaying(); break;
        case Screen::GameOver: handleGameOver(); break;
    }

    // In AI mode, automatically search whenever it becomes the computer's turn.
    if (screen_ == Screen::Playing && mode_ == Mode::VsAI && !thinking_ && board_.toMove() != human_)
        startAI(false);
}


Game::~Game()
{
    waitForAI();
}
