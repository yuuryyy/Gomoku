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


        void                                    pollAI();
        void                                    playMove(int idx);
        void                                    startGame(Mode m);
        void                                    startAI(bool asSuggestion);
        void                                    waitForAI();
        void                                    handleMenu();
        void                                    handlePlaying();
        void                                    handleGameOver();

    public:

        Game();
        ~Game();
        Game(const Game&) = delete;
        Game& operator=(const Game&) = delete;

        // Getters and setters for the game's private state.
        std::chrono::steady_clock::time_point   getstarted() const;
        const SearchInfo&                       getresult() const;
        std::thread&                            getworker();
        const Board&                            getboard() const;
        Screen                                  getScreen() const;
        Player                                  gethuman() const;
        Player                                  getwinner() const;
        double                                  getaiMs() const;
        double                                  getthinkingMs() const;
        Mode                                    getmode() const;
        bool                                    getthinking() const;
        bool                                    getbyCapture() const;
        bool                                    getresultIsSuggestion() const;
        bool                                    getisDraw() const;
        bool                                    getready() const;
        int                                     getlastMove() const;
        int                                     gethover() const;
        int                                     getmoves() const;
        int                                     getsuggestion() const;

        void                                    setboard(const Board& board);
        void                                    setworker(std::thread worker);
        void                                    setmode(Mode mode);
        void                                    sethuman(Player human);
        void                                    setScreen(Screen screen);
        void                                    setwinner(Player winner);
        void                                    setbyCapture(bool byCapture);
        void                                    setisDraw(bool draw);
        void                                    setwantsQuit(bool quit);
        void                                    setlastMove(int lastMove);
        void                                    sethover(int hover);
        void                                    setmoves(int moves);
        void                                    setsuggestion(int suggestion);
        void                                    setaiMs(double aiMs);
        void                                    setthinking(bool thinking);
        void                                    setready(bool ready);
        void                                    setresultIsSuggestion(bool isSuggestion);
        void                                    setresult(const SearchInfo& result);
        void                                    setstarted(std::chrono::steady_clock::time_point started);



        void                                    update();
        bool                                    wantsQuit() const;
        bool                                    humanCanPlay() const;
};
