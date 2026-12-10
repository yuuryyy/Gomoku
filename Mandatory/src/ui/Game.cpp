#include "ui/Game.hpp"
#include "ui/Audio.hpp"
#include "ui/Renderer.hpp"
#include "ui/Theme.hpp"
#include "ai/Evaluator.hpp"
#include "ai/MoveGen.hpp"
#include "raylib.h"
#include <algorithm>
#include <cstdlib>
#include <random>
#include <vector>

namespace
{
    // Search limits. The subject asks for depth >= 10 and < 0.5 s per move on
    // average (the "Hard" level); the time limit is a safety net, depth 10 is
    // normally reached well before it. Medium searches less deep.
    // Easy is meant to be beaten in about 10 moves: it looks only 1 move ahead
    // and, more than half of the time, plays a random nearby cell instead of
    // its best move (measured: a strong player wins in 5 to 8 moves).
    constexpr int AI_TIME_LIMIT_MS   = 450;
    constexpr int AI_DEPTH[3]        = {1, 5, 10};  // Easy, Medium, Hard
    constexpr int EASY_MISTAKE_PCT   = 55;          // chance of a careless move

    // Easy's careless move: any legal candidate near the stones.
    int carelessMove(const Board& b)
    {
        static std::mt19937 rng{std::random_device{}()};
        ScoredMove moves[CELLS];
        const int count = generateMoves(b, moves);
        std::vector<int> legal;
        for (int i = 0; i < count; i++)
            if (b.isLegal(moves[i].move))
                legal.push_back(moves[i].move.idx);
        if (legal.empty())
            return -1;
        return legal[std::uniform_int_distribution<size_t>(0, legal.size() - 1)(rng)];
    }

    bool rollPercent(int pct)
    {
        static std::mt19937 rng{std::random_device{}()};
        return std::uniform_int_distribution<int>(0, 99)(rng) < pct;
    }

    constexpr int CENTER = (N / 2) * N + N / 2;    // K10, the middle of the goban

    // Hints allowed per player and per game (menu setting). -1 = unlimited.
    constexpr int HINT_LIMITS[3] = {3, 5, -1};

    // Swap opening played by the AI when it is the opener: a balanced shape
    // (Black K10, White L11, Black L9).
    constexpr int SWAP_STONES[3] = {CENTER, CENTER - N + 1, CENTER + N + 1};

    // True if the left button was just pressed inside r (plays a click sound).
    bool clicked(Rectangle r)
    {
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || !CheckCollisionPointRec(GetMousePosition(), r))
            return false;
        Audio::play(Sfx::Click);
        return true;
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

    // Distance from the center, counted in intersections along a row, a
    // column or a diagonal (a square ring around the center).
    int distanceFromCenter(int idx)
    {
        return std::max(std::abs(idxX(idx) - N / 2), std::abs(idxY(idx) - N / 2));
    }

    // Pro / Long Pro: minimum distance of Black's second stone.
    int proDistance(Opening o)
    {
        return o == Opening::LongPro ? 4 : 3;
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

    if (IsKeyPressed(KEY_D))                         // 3. keys valid everywhere
        _debug = !_debug;
    if (IsKeyPressed(KEY_T))
        Theme::next();
    if (IsKeyPressed(KEY_M))
        Audio::toggle();

    switch (_screen)                                 // 4. input for this screen
    {
        case Screen::Menu:     handleMenu();     break;
        case Screen::Playing:  handlePlaying();  break;
        case Screen::GameOver: handleGameOver(); break;
    }

    // 5. Against the AI: act as soon as it is the AI's turn.
    if (_screen == Screen::Playing && !_thinking && aiToAct())
    {
        if (_choosing)
            aiChooseColor();                         // Swap: pick a color
        else if (const int m = openingAIMove(); m >= 0)
            playMove(m);                             // move fixed by the opening rule
        else
            startAI(false);                          // normal move: search
    }
}

void Game::handleMenu()
{
    // Button indexes match the order in which Renderer draws the menu.
    if (clicked(layout::menuButton(0)))
        startGame(Mode::VsAI);
    else if (clicked(layout::menuButton(1)))
        startGame(Mode::Hotseat);
    else if (clicked(layout::menuButton(2)))
        _humanChoice = opponent(_humanChoice);
    else if (clicked(layout::menuButton(3)))
        _difficulty = Difficulty((int(_difficulty) + 1) % 3);
    else if (clicked(layout::menuButton(4)))
        _opening = Opening((int(_opening) + 1) % 4);
    else if (clicked(layout::menuButton(5)))
        _hintOption = (_hintOption + 1) % 3;
    else if (clicked(layout::menuButton(6)))
        Theme::next();
    else if (clicked(layout::menuButton(7)))
        Audio::toggle();
    else if (clicked(layout::menuButton(8)) || IsKeyPressed(KEY_ESCAPE))
        _quit = true;
}

void Game::handlePlaying()
{
    if (IsKeyPressed(KEY_ESCAPE) || clicked(layout::panelButton(3)))
    {
        stopAI();
        _screen = Screen::Menu;
        return;
    }
    if (IsKeyPressed(KEY_R) || clicked(layout::panelButton(2)))
    {
        startGame(_mode);
        return;
    }
    if (IsKeyPressed(KEY_U) || clicked(layout::panelButton(1)))
    {
        undoMove();
        return;
    }
    // Swap: the second player picks a color.
    if (humanChoosesColor())
    {
        if (IsKeyPressed(KEY_W) || clicked(layout::choiceButton(0)))
            chooseColor(false);
        else if (IsKeyPressed(KEY_B) || clicked(layout::choiceButton(1)))
            chooseColor(true);
        return;
    }
    // Hint (both modes): ask the AI where the player should play. The move
    // is only shown, not played. Pressing again hides it (for free). Each
    // player has a limited number of hints per game (menu setting).
    if (humanCanPlay() && (IsKeyPressed(KEY_S) || clicked(layout::panelButton(0))))
    {
        if (_suggestion >= 0)
        {
            _suggestion = -1;
            return;
        }
        if (hintsLeft() == 0)
        {
            Audio::play(Sfx::Forbidden);   // no hint left for this player
            return;
        }
        _hintsUsed[int(_board.getToMove())]++;
        const int fixed = openingAIMove();
        if (fixed >= 0)
            _suggestion = fixed;
        else
            startAI(true);
        return;
    }
    if (humanCanPlay() && _hover >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (canPlayAt(_hover))
            playMove(_hover);
        else if (_board.getAt(_hover) == Player::None)
            Audio::play(Sfx::Forbidden);
    }
}

void Game::handleGameOver()
{
    if (IsKeyPressed(KEY_R) || clicked(layout::panelButton(2)))
        startGame(_mode);
    else if (IsKeyPressed(KEY_U) || clicked(layout::panelButton(1)))
        undoMove();
    else if (IsKeyPressed(KEY_ESCAPE) || clicked(layout::panelButton(3)))
        _screen = Screen::Menu;
}

// ============================================================================
// Match state
// ============================================================================
void Game::startGame(Mode mode)
{
    stopAI();   // never let an old search finish on the new board
    _board      = Board();
    _history.clear();
    _mode       = mode;
    _human      = _humanChoice;
    _screen     = Screen::Playing;
    _winner     = Player::None;
    _byCapture  = false;
    _draw       = false;
    _choosing   = false;
    _swapped    = false;
    _suggestion = -1;
    _hintsUsed[1] = _hintsUsed[2] = 0;
    _lastSearch = SearchInfo();
    _searchCount = 0;
    _totalAiMs   = 0.0;
}

// Plays a (legal) move, plays its sound and checks whether the game is over.
void Game::playMove(int idx)
{
    const Player mover = _board.getToMove();
    const int capturesBefore = _board.getCaptures(mover);
    _history.push_back(_board.play(Move{int16_t(idx)}));
    _suggestion = -1;
    Audio::play(_board.getCaptures(mover) > capturesBefore ? Sfx::Capture : Sfx::Place);

    _winner = _board.winner();
    if (_winner != Player::None)
    {
        _byCapture = _board.getCaptures(_winner) >= WIN_CAPTURES;
        _screen = Screen::GameOver;
        const bool aiWon = _mode == Mode::VsAI && _winner != _human;
        Audio::play(aiWon ? Sfx::Lose : Sfx::Win);
    }
    else if (!hasLegalMove(_board))
    {
        _draw = true;
        _screen = Screen::GameOver;
        Audio::play(Sfx::Lose);
    }
    else if (_opening == Opening::Swap && _history.size() == 3)
        _choosing = true;   // the 3 opening stones are down: choose colors
}

// Bonus: takes back the last move. Against the AI, it takes back moves until
// it is the human's turn again (usually the AI's answer + the human's move).
void Game::undoMove()
{
    if (_history.empty())
        return;
    stopAI();
    _screen = Screen::Playing;
    _winner = Player::None;
    _byCapture = false;
    _draw = false;
    _suggestion = -1;
    do
    {
        _board.undo(_history.back());
        _history.pop_back();
        // Swap: going back to (or before) the 3rd stone cancels the color choice.
        if (_opening == Opening::Swap && _history.size() <= 3)
        {
            _human = _humanChoice;
            _swapped = false;
            _choosing = _history.size() == 3;
        }
    } while (_mode == Mode::VsAI && !_history.empty() && aiToAct());

    // The debug markers described the old position: hide them.
    _lastSearch.rootScores.clear();
    _lastSearch.pv.clear();
}

int Game::getHintLimit() const
{
    return HINT_LIMITS[_hintOption];
}

// Undo does not give hints back: they are counted when asked.
int Game::hintsLeft() const
{
    const int limit = getHintLimit();
    if (limit < 0)
        return -1;
    return std::max(0, limit - _hintsUsed[int(_board.getToMove())]);
}

int Game::getLastMove() const
{
    return _history.empty() ? -1 : _history.back().move.idx;
}

bool Game::humanCanPlay() const
{
    if (_screen != Screen::Playing || _thinking || _choosing)
        return false;
    return _mode == Mode::Hotseat || !aiToAct();
}

bool Game::humanChoosesColor() const
{
    return _screen == Screen::Playing && _choosing && !aiToAct();
}

// The full legality check used for clicks: the subject's rules (occupied
// cell, double-three) plus the restriction of the chosen opening.
bool Game::canPlayAt(int idx) const
{
    if (!_board.isLegal(Move{int16_t(idx)}))
        return false;
    if (_opening == Opening::Pro || _opening == Opening::LongPro)
    {
        if (_history.size() == 0)
            return idx == CENTER;
        if (_history.size() == 2)
            return distanceFromCenter(idx) >= proDistance(_opening);
    }
    return true;
}

// Explains the opening rule when it currently restricts the players.
const char* Game::openingHint() const
{
    if (_screen != Screen::Playing)
        return nullptr;
    const size_t moves = _history.size();
    if (_opening == Opening::Pro || _opening == Opening::LongPro)
    {
        if (moves == 0)
            return "Pro rule: Black starts in the center";
        if (moves == 2)
            return _opening == Opening::Pro ? "Pro rule: 3+ away from the center"
                                            : "Long Pro: 4+ away from the center";
    }
    if (_opening == Opening::Swap)
    {
        if (moves < 3)
            return "Swap: the opener places B, W, B";
        if (_choosing)
            return "Swap: second player picks a color";
    }
    return nullptr;
}

// ============================================================================
// Opening rules
// ============================================================================
bool Game::inSwapOpening() const
{
    return _opening == Opening::Swap && _history.size() < 3;
}

// True when the AI must do something now (place a stone or choose a color).
// In Swap, the opener is the player who chose Black in the menu: the human
// if _humanChoice is Black, the AI otherwise.
bool Game::aiToAct() const
{
    if (_mode != Mode::VsAI || _screen != Screen::Playing)
        return false;
    const bool humanOpens = _humanChoice == Player::Black;
    if (_choosing)
        return humanOpens;              // the second player chooses
    if (inSwapOpening())
        return !humanOpens;             // the opener places the 3 stones
    return _board.getToMove() != _human;
}

// A move the AI must play because of the opening rule, or -1 if the normal
// search should be used. The search only looks near existing stones, so it
// could never find a Pro move "3 away from the center" by itself.
int Game::openingAIMove() const
{
    if (inSwapOpening())
        return SWAP_STONES[_history.size()];
    if (_opening != Opening::Pro && _opening != Opening::LongPro)
        return -1;
    if (_history.size() == 0)
        return CENTER;
    if (_history.size() != 2)
        return -1;

    // Black's 2nd stone: the best cell on the closest allowed ring, according
    // to the heuristic.
    const Player me = _board.getToMove();
    int best = -1, bestScore = 0;
    for (int i = 0; i < CELLS; i++)
    {
        if (distanceFromCenter(i) != proDistance(_opening) || !canPlayAt(i))
            continue;
        Board copy = _board;
        copy.play(Move{int16_t(i)});
        const int score = Evaluator::evaluate(copy, me);
        if (best < 0 || score > bestScore)
        {
            best = i;
            bestScore = score;
        }
    }
    return best;
}

// Swap: the second player keeps White, or takes Black (and the opener then
// continues with White). It is White's turn either way.
void Game::chooseColor(bool secondTakesBlack)
{
    _choosing = false;
    _swapped = secondTakesBlack;
    if (_mode == Mode::VsAI)
    {
        const bool humanOpened = _humanChoice == Player::Black;
        const bool humanIsSecond = !humanOpened;
        _human = (humanIsSecond == secondTakesBlack) ? Player::Black : Player::White;
    }
}

// Swap, AI as second player: it takes Black if the heuristic says the
// position is bad for White (the side to move).
void Game::aiChooseColor()
{
    chooseColor(Evaluator::evaluate(_board, Player::White) < 0);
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
    // Hints always use the full-strength search, whatever the AI level.
    const int depth = asSuggestion ? AI_DEPTH[int(Difficulty::Hard)] : AI_DEPTH[int(_difficulty)];

    // The worker gets its own copy of the board: the UI thread can keep
    // reading _board while the AI plays and undoes moves on the copy.
    auto job = [this, depth, copy = _board]() mutable
    {
        SearchInfo info;
        try
        {
            info = findBestMove(copy, AI_TIME_LIMIT_MS, depth, &_cancel);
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
    {
        _suggestion = idx;
        return;
    }
    if (_difficulty == Difficulty::Easy && rollPercent(EASY_MISTAKE_PCT))
    {
        const int careless = carelessMove(_board);
        if (careless >= 0)
            idx = careless;
    }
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
