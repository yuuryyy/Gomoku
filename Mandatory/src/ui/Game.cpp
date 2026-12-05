#include "ui/Game.hpp"
#include "ui/Renderer.hpp"
#include "raylib.h"
#include <stdexcept>
#include <utility>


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
        for (int i = 0; i < CELLS; i++) {
            if (b.isLegal(Move{int16_t(i)}))
                return i;
        }
        return -1;
    }

}

Game::Game(): board_({}),screen_(Screen::Menu), mode_(Mode::VsAI), human_(Player::Black), winner_(Player::None), byCapture_(false), draw_(false), quit_(false), last_(-1), hover_(-1), moves_(0), suggestion_(-1), aiMs_(-1.0), worker_({}), thinking_(false), ready_(false), resultIsSuggestion_(false), result_(SearchInfo{}), started_(std::chrono::steady_clock::time_point{})
{
}

void Game::startGame(Mode m)
{
    // Join any old search before replacing the board it was based on.
    waitForAI();
    setboard(Board{});
    setmode(m);
    setScreen(Screen::Playing);
    setwinner(Player::None);
    setbyCapture(false);
    setisDraw(false);
    setlastMove(-1);
    setsuggestion(-1);
    setmoves(0);
    setaiMs(-1.0);
}

void Game::handleMenu()
{
    // Button indexes correspond to the menuButton positions drawn by Renderer.
    if (clicked(layout::menuButton(0))) {
        startGame(Mode::VsAI);
    } else if (clicked(layout::menuButton(1))) {
        sethuman(opponent(gethuman()));
    } else if (clicked(layout::menuButton(2))) {
        startGame(Mode::Hotseat);
    } else if (clicked(layout::menuButton(3)) || IsKeyPressed(KEY_ESCAPE)) {
        setwantsQuit(true);
    }
}

void Game::handlePlaying()
{
    // Navigation and restart take precedence over moves and suggestions.
    if (IsKeyPressed(KEY_ESCAPE) || clicked(layout::panelButton(2))) {
        waitForAI();
        setScreen(Screen::Menu);
        return;
    }
    if (IsKeyPressed(KEY_R) || clicked(layout::panelButton(1))) {
        startGame(getmode());
        return;
    }
    if (getmode() == Mode::Hotseat && humanCanPlay()
        && (IsKeyPressed(KEY_S) || clicked(layout::panelButton(0)))) {
        startAI(true);
        return;
    }
    if (humanCanPlay() && gethover() >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)
        && getboard().isLegal(Move{int16_t(gethover())})) {
        playMove(gethover());
    }
}

void Game::handleGameOver()
{
    // A finished match can be replayed in the same mode or exited to the menu.
    if (IsKeyPressed(KEY_R) || clicked(layout::panelButton(1))) {
        startGame(getmode());
    } else if (IsKeyPressed(KEY_ESCAPE) || clicked(layout::panelButton(2))) {
        setScreen(Screen::Menu);
    }
}

void Game::waitForAI()
{
    // Joining guarantees the worker no longer references this Game before teardown/reset.
    if (getworker().joinable()) {
        getworker().join();
    }
    setthinking(false);
    setready(false);
}

double Game::getthinkingMs() const
{
    if (!getthinking())
        return 0.0;
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - getstarted()).count();
}

bool Game::humanCanPlay() const
{
    // Prevent input while searching or when the AI owns the current turn.
    if (getScreen() != Screen::Playing || getthinking())
        return false;
    return getmode() == Mode::Hotseat || getboard().getToMove() == gethuman();
}


void Game::startAI(bool asSuggestion)
{
    if (getthinking())
        return;
    setresultIsSuggestion(asSuggestion);
    setready(false);
    setthinking(true);
    setstarted(std::chrono::steady_clock::now());

    // Search a snapshot: only the main thread is allowed to mutate board_.
    Board copy = getboard();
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
        setresult(info);
        setready(true);
    };

    try {
        setworker(std::thread(job));
    } catch (...) {
        // If thread creation fails, run the same job synchronously.
        job();
    }
}

void Game::playMove(int idx)
{
    // Board::play advances the turn and applies any captures for this move.
    Board board = getboard();
    board.play(Move{int16_t(idx)});
    setboard(board);
    setlastMove(idx);
    setsuggestion(-1);
    setmoves(getmoves() + 1);

    const Player winner = board.winner();
    setwinner(winner);
    if (winner != Player::None) {
        setbyCapture(board.getCaptures(winner) >= WIN_CAPTURES);
        setScreen(Screen::GameOver);
    } else if (anyLegal(board) < 0) {
        // No empty legal cell remains and neither player has already won.
        setisDraw(true);
        setScreen(Screen::GameOver);
    }
}

void Game::pollAI()
{
    if (!getthinking() || !getready()) {
        return;
    }
    if (getworker().joinable()) {
        getworker().join();
    }
    setthinking(false);
    setaiMs(getresult().ms);

    int idx = getresult().best.idx;
    // Never trust a search result without checking it against the current board.
    if (!getboard().isLegal(Move{int16_t(idx)})) {
        idx = anyLegal(getboard());
    }
    if (idx < 0 || getScreen() != Screen::Playing) {
        return;
    }

    if (getresultIsSuggestion()) {
        setsuggestion(idx);
    } else {
        playMove(idx);
    }
}

void Game::update()
{
    // Consume a completed search before handling this frame's user input.
    pollAI();
    sethover(Renderer::cellAt(GetMousePosition()));

    switch (getScreen()) {
        case Screen::Menu:     handleMenu(); break;
        case Screen::Playing:  handlePlaying(); break;
        case Screen::GameOver: handleGameOver(); break;
    }

    // In AI mode, automatically search whenever it becomes the computer's turn.
    if (getScreen() == Screen::Playing && getmode() == Mode::VsAI
            && !getthinking() && getboard().getToMove() != gethuman())
        startAI(false);
}


bool Game::wantsQuit() const
{
    return quit_;
}


//getters and setters
Screen Game::getScreen() const
{
    return screen_;
}

Mode Game::getmode() const
{
    return mode_;
}

std::thread& Game::getworker()
{
    return worker_;
}

const Board& Game::getboard() const
{
    return board_;
}

bool Game::getready() const
{
    return ready_;
}

Player Game::gethuman() const
{
    return human_;
}

bool Game::getresultIsSuggestion() const
{
    return resultIsSuggestion_;
}

const SearchInfo& Game::getresult() const
{
    return result_;
}

std::chrono::steady_clock::time_point Game::getstarted() const
{
    return started_;
}

void Game::setboard(const Board& board)
{
    board_ = board;
}

void Game::setworker(std::thread worker)
{
    worker_ = std::move(worker);
}

void Game::setmode(Mode mode)
{
    mode_ = mode;
}

void Game::sethuman(Player human)
{
    if (human != Player::Black && human != Player::White)
        throw std::invalid_argument("human player must be Black or White");
    human_ = human;
}

void Game::setScreen(Screen screen)
{
    screen_ = screen;
}

void Game::setwinner(Player winner)
{
    winner_ = winner;
}

void Game::setbyCapture(bool byCapture)
{
    byCapture_ = byCapture;
}

void Game::setisDraw(bool draw)
{
    draw_ = draw;
}

void Game::setwantsQuit(bool quit)
{
    quit_ = quit;
}

void Game::setlastMove(int lastMove)
{
    last_ = lastMove;
}

void Game::sethover(int hover)
{
    hover_ = hover;
}

void Game::setmoves(int moves)
{
    moves_ = moves;
}

void Game::setsuggestion(int suggestion)
{
    suggestion_ = suggestion;
}

void Game::setaiMs(double aiMs)
{
    aiMs_ = aiMs;
}

void Game::setthinking(bool thinking)
{
    thinking_ = thinking;
}

void Game::setready(bool ready)
{
    ready_ = ready;
}

void Game::setresultIsSuggestion(bool isSuggestion)
{
    resultIsSuggestion_ = isSuggestion;
}

void Game::setresult(const SearchInfo& result)
{
    result_ = result;
}

void Game::setstarted(std::chrono::steady_clock::time_point started)
{
    started_ = started;
}

int Game::getlastMove() const
{
    return last_;
}

int Game::gethover() const
{
    return hover_;
}

int Game::getmoves() const
{
    return moves_;
}

int Game::getsuggestion() const
{
    return suggestion_;
}

double Game::getaiMs() const
{
    return aiMs_;
}

bool Game::getthinking() const
{
    return thinking_;
}

Player Game::getwinner() const
{
    return winner_;
}

bool Game::getbyCapture() const
{
    return byCapture_;
}

bool Game::getisDraw() const
{
    return draw_;
}


Game::~Game()
{
    waitForAI();
}
