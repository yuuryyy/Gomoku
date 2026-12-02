#pragma once

#include <atomic>
#include <chrono>
#include <thread>
#include "Types.hpp"
#include "core/Board.hpp"
#include "ai/Search.hpp"

enum class Screen { Menu, Playing, GameOver };
enum class Mode { VsAI, Hotseat };

// Owns the match state and translates user/AI actions into board updates.
class Game {
public:
    Game();
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void update();

    Screen screen() const       { return screen_; }
    Mode mode() const           { return mode_; }
    const Board& board() const  { return board_; }
    Player human() const        { return human_; }
    int lastMove() const        { return last_; }
    int hover() const           { return hover_; }
    int moves() const           { return moves_; }
    int suggestion() const      { return suggestion_; }
    double aiMs() const         { return aiMs_; }
    bool thinking() const       { return thinking_; }
    double thinkingMs() const;
    Player winner() const       { return winner_; }
    bool byCapture() const      { return byCapture_; }
    bool isDraw() const         { return draw_; }
    bool wantsQuit() const      { return quit_; }
    bool humanCanPlay() const;

private:
    void startGame(Mode m);
    void playMove(int idx);
    void startAI(bool asSuggestion);
    void pollAI();
    void waitForAI();
    void handleMenu();
    void handlePlaying();
    void handleGameOver();

    Board board_;
    Screen screen_ = Screen::Menu;
    Mode mode_ = Mode::VsAI;
    Player human_ = Player::Black;
    Player winner_ = Player::None;
    bool byCapture_ = false;
    bool draw_ = false;
    bool quit_ = false;
    int last_ = -1;
    int hover_ = -1;
    int moves_ = 0;
    int suggestion_ = -1;
    double aiMs_ = -1.0;

    // Search runs on a private board copy so it never races with UI mutations.
    std::thread worker_;
    std::atomic<bool> thinking_{false};
    std::atomic<bool> ready_{false};
    // Distinguishes an AI turn from a requested hotseat hint when search finishes.
    bool resultIsSuggestion_ = false;
    SearchInfo result_;
    // Start time used to show live thinking duration in the UI.
    std::chrono::steady_clock::time_point started_;
};
