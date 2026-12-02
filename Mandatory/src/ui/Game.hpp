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

    private:
    
        Board                                   board_;
        Screen                                  screen_;
        Mode                                    mode_ ;
        Player                                  human_;
        Player                                  winner_;
        bool                                    byCapture_;
        bool                                    draw_ ;
        bool                                    quit_;
        int                                     last_;
        int                                     hover_;
        int                                     moves_;
        int                                     suggestion_;
        double                                  aiMs_;
        
        // Search runs on a private board copy so it never races with UI mutations.
        std::thread                             worker_;
        std::atomic<bool>                       thinking_;
        std::atomic<bool>                       ready_;
        
        // Distinguishes an AI turn from a requested hotseat hint when search finishes.
        bool                                    resultIsSuggestion_;
        SearchInfo                              result_;
        
        // Start time used to show live thinking duration in the UI.
        std::chrono::steady_clock::time_point   started_;


        void startGame(Mode m);
        void playMove(int idx);
        void startAI(bool asSuggestion);
        void pollAI();
        void waitForAI();
        void handleMenu();
        void handlePlaying();
        void handleGameOver();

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
};
