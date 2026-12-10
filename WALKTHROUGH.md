# Walkthrough: from `main()` to the last line

This file follows the program in the order it actually runs. Each step names
the file and function, so you can open the code next to it.

```text
main()                                   src/main.cpp
 ├─ InitWindow ...                        open the raylib window
 ├─ Audio::init()                         src/ui/Audio.*   (bonus: sounds)
 ├─ Game game                             src/ui/Game.*
 └─ loop, 60 times per second:
     ├─ game.update()                     input + rules + AI
     │   ├─ pollAI()                      collect a finished AI search
     │   ├─ handleMenu / handlePlaying / handleGameOver
     │   │      └─ playMove()  →  Board::play()  →  Board::winner()
     │   └─ startAI()  →  thread  →  findBestMove()          src/ai/Search.*
     │                                  └─ negamax()  →  generateMoves()   src/ai/MoveGen.*
     │                                               →  Evaluator::evaluate() src/ai/Evaluator.*
     └─ Renderer::draw(game)              src/ui/Renderer.*   colors from src/ui/Theme.*
```

The bonus features are described in section 11.

---

## 1. Start-up: `main()` (`src/main.cpp`)

1. `SetTraceLogLevel`, `SetConfigFlags`, `InitWindow(1100, 800, "Gomoku")`
   open the window. If the window cannot be opened, the program prints an
   error and returns 1 instead of crashing.
2. The window is resizable and high-DPI aware. `sizeToMonitor()` grows it to
   90 % of the screen, centered.
   `SetTargetFPS(60)` caps the loop at 60 frames per second.
   `SetExitKey(KEY_NULL)` stops raylib from quitting on `Esc`, because we use
   `Esc` to go back to the menu.
   `Audio::init()` opens the sound card and builds the sound effects (bonus,
   section 11). Without a sound card the game just stays silent.
3. `Game game;` builds the match controller. Its members start with their
   default values (`Screen::Menu`, `Mode::VsAI`, human = Black). Its `Board`
   member is built too:
   - `Board::Board()` fills the 361 cells with `Player::None`, gives the move
     to Black and sets both capture counts to 0.
   - The first time a board is used, `keys()` creates the **Zobrist keys**:
     one random 64-bit number for every (cell, color) pair, for the side to
     move and for each capture count. The position's hash is the XOR of the
     keys that apply.
4. The whole program runs inside `try { ... } catch`, so any exception is
   printed and the window is closed cleanly. The subject says the program must
   never crash.

## 2. The game loop

```cpp
while (!WindowShouldClose() && !game.wantsQuit())
{
    game.update();          // think
    BeginDrawing();
    Renderer::draw(game);   // show
    EndDrawing();
}
```

Before that, `F` / `F11` toggles full screen, and `fitToWindow()` computes a
`Camera2D` that zooms the 1100 x 800 design into the real window (centered,
proportions kept). It also gives raylib the inverse transformation for the
mouse, so `GetMousePosition()` always returns design coordinates and the rest
of the code never knows the real window size. `usePixelCoordinates()` sets
the drawing area to the real framebuffer pixels each frame, because on Retina
Macs raylib's own screen size can switch between points and pixels after a
resize.

Each frame then does two things in order: `update()` changes the state, then
`draw()` displays it. The Renderer only reads the game through `const`
getters, so drawing never changes anything.

## 3. One frame: `Game::update()` (`src/ui/Game.cpp`)

1. `pollAI()`: if the AI thread has finished, use its move (section 6).
2. `_hover = Renderer::cellAt(mouse)` finds which intersection the mouse is on.
   It rounds the mouse position to the grid and accepts it only if the mouse
   is within one stone radius.
3. `D` turns the debug view on or off, `T` changes the theme, `M` turns the
   sound on or off.
4. Depending on the screen:
   - **`handleMenu()`**: "Player vs AI" and "Two players" call
     `startGame(mode)`, which resets the board and every counter. The other
     buttons change the settings: your color, the AI level, the opening rule,
     the theme and the sound.
   - **`handlePlaying()`**: `Esc` goes to the menu, `R` restarts, `U` undoes,
     and `S` (or the **Hint** button) asks the AI where the player should
     play, in both modes. `startAI(true)` runs the normal search, and the
     result is only shown, never played. Pressing again hides the hint.
     Each player has a limited number of hints per game (3, 5 or unlimited,
     chosen in the menu): `_hintsUsed` counts them per color, `hintsLeft()`
     gives what remains, and undo does not give hints back.
     A click on a cell that
     `canPlayAt()` accepts calls `playMove()` (section 4). A click on a
     forbidden cell plays the "forbidden" sound.
   - **`handleGameOver()`**: `R` plays again, `U` undoes the winning move,
     `Esc` goes to the menu.
5. In vs-AI mode, when `aiToAct()` says it is the AI's turn and it is not
   already thinking, the AI acts: it chooses a color (Swap opening), plays a
   move imposed by the opening rule (`openingAIMove()`), or starts a search
   with `startAI(false)` (section 5).

## 4. A human plays a stone

### 4.1 Is the move legal? `Board::isLegal()` (`src/core/Board.cpp`)

A move is legal when the cell is empty and the move is **not a
double-three**. A double-three that also captures a pair is allowed.

- `wouldCapture(idx, p)` looks in the 8 directions for `p O O p`: the new
  stone, two enemy stones, then one of p's own stones.
- `isDoubleThree(idx, p)` counts in how many of the 4 axes `isFreeThree` is
  true, and returns true if there are 2 or more.
- `isFreeThree(idx, p, d)` copies the 11 cells around `idx` on axis `d` into
  an array (`1` = mine, `0` = empty, `-1` = enemy or edge) and pretends the
  new stone is placed. Then it asks: *is there one more empty cell that would
  make an open four (`_XXXX_`) containing the new stone?* If yes, the move
  makes a free-three. This one test covers `_XXX_`, `_XX_X_` and `_X_XX_`,
  and it rejects threes that are already blocked.

### 4.2 Playing it: `Game::playMove()` → `Board::play()`

`Board::play(move)`:

1. puts the stone on the board and XORs its Zobrist key into the hash;
2. remembers it as that player's `_lastMove`;
3. for each of the 8 directions, checks for `me O O me`. If it matches, it
   removes the two stones, updates the hash and records them in the
   `UndoInfo`;
4. adds the captured stones to the player's capture count;
5. passes the turn to the other player.

It returns an `UndoInfo` so that `Board::undo()` can restore the exact
previous position. The AI depends on this: it plays and undoes millions of
moves.

### 4.3 Is the game over? `Board::winner()`

`mover` is the player who just moved, and `next` is the player to move now.

1. `mover` has 10 or more captured stones → `mover` wins by capture.
2. `next` still has a five → `next` wins. That five was made on `next`'s
   previous turn, and `mover` had one turn to break it but did not.
3. `mover` has just made a five → `mover` wins, **unless**
   `canBreakFive(mover)` is true. In that case the game goes on, and `next`
   must break the line now.
4. Otherwise there is no winner yet.

`hasFive(p)` only checks lines through p's last stone, because a five can
only appear where a stone was just placed. `canBreakFive` handles the
**endgame-capture rule**: on a copy of the board it tries every capture the
opponent could make. If one of them breaks the line, or gives the opponent
10 captured stones, the five does not win yet.

Back in `playMove()`, if there is a winner, the screen switches to
`GameOver`. If the next player has no legal move at all, the game is a draw.

## 5. The AI's turn: `Game::startAI()`

The search can take a few hundred milliseconds. If it ran on the main thread,
the window would freeze. So `startAI()`:

1. copies the board (`copy = _board`) — the AI only ever touches its own copy;
2. starts a `std::thread` that calls
   `findBestMove(copy, 450 ms, depth 10, &_cancel)`;
3. when the search ends, the thread stores the result in `_result` and sets
   the atomic flag `_ready = true`.

While the AI thinks, the panel shows a live timer: `getThinkingMs()` is the
time since `_started`. `_cancel` lets the game stop a running search when you
restart or go back to the menu.

## 6. Inside the AI: `findBestMove()` (`src/ai/Search.cpp`)

### 6.1 Iterative deepening: `Searcher::run()`

1. `orderedMoves(root)` picks the 8 best candidate moves (section 6.3).
2. It searches depth 1, then 2, then 3, up to 10. Each depth scores every root
   move with `searchChild` → `negamax`, and the best one becomes `info.best`.
   After each depth, the root moves are re-sorted so the best one goes first
   next time, which makes alpha-beta much more efficient.
3. If the time limit is reached in the middle of a depth, that unfinished
   depth is thrown away and the last finished one is kept.
4. If a sure win or loss is found, it stops early.
5. It rebuilds the **principal variation** (the line it expects to be played)
   from the transposition table, for the debug view.

### 6.2 `negamax(board, depth, alpha, beta, ply)`

This is Min-Max written in one function. It returns the position's score for
the player to move.

1. **Finished game?** `board.winner()`. A win scores `WIN - ply`, so a faster
   win is better; a loss scores `-(WIN - ply)`.
2. **Depth 0?** Return `Evaluator::evaluate(board, player to move)`
   (section 7).
3. **Transposition table:** look up `hash % table size`. If this position was
   already searched at least this deep, reuse the score, or use it to narrow
   alpha/beta. The stored best move is tried first.
4. **Moves:** `orderedMoves()` gives the best `beamWidth(ply)` legal moves.
   The beam is 8, 6, 5, 4, 4, 3, 3, 3, 2, 2 moves from the root down.
5. For each move: `play` → `searchChild` → `undo`.
   - `searchChild` returns `-negamax(child)`. The minus sign is the whole idea
     of negamax: what is good for my opponent is bad for me.
   - **Principal Variation Search (PVS):** the first move gets the full
     `(alpha, beta)` window. The others first get the zero-width window
     `(alpha, alpha+1)`, which only answers "is it better than alpha?". The
     answer is usually no, which is cheap to prove. If the answer is yes, the
     move is searched again with the full window.
6. **Alpha-beta:**
   - `alpha` is the best score I'm already guaranteed elsewhere.
   - `beta` is the most the opponent will let me get.
   - When a move reaches `alpha >= beta`, the opponent would never let the
     game get here, so the remaining moves are skipped. This is a
     **cut-off**.
   - The move that caused it is saved as a *killer move* and in the *history
     table*, so it is tried early in other positions.
7. **Store** the result in the transposition table. The flag records whether
   the score is exact, a lower bound or an upper bound.

### 6.3 Which moves? `generateMoves()` (`src/ai/MoveGen.cpp`)

1. `collectCandidates`: only empty cells 1 or 2 steps away from a stone along
   the 8 lines. Moves far from every stone are almost never good. On an empty
   board the only candidate is the center.
2. Each candidate gets a quick score from `lineGains`. On each axis it looks at
   the five 5-cell windows that contain the cell:
   - `attack` is what I build by playing there,
   - `defense` is what I take away from the opponent.
   - There is a bonus for capturing, and for playing where the opponent could
     capture.
3. **Forced moves:**
   - If I can make five now, only those moves are returned.
   - If the opponent threatens to make five, only the blocks and my captures
     are returned.
   - This keeps the beam from ever missing an immediate threat.
4. Back in `orderedMoves`, the search adds its own bonuses (TT move, killers,
   history), sorts the moves and keeps the first `beamWidth(ply)` that are
   legal. Legality is checked this late because the double-three test is the
   expensive part.

## 7. The heuristic: `Evaluator::evaluate()` (`src/ai/Evaluator.cpp`)

The heuristic answers the question "who is better, and by how much?" for a
position that is not finished.

1. **Windows of five.** Every line of the board (96 lines) is scanned with a
   sliding 5-cell window, 1020 windows in total.
   - A window that holds only my stones (and empty cells) can still become my
     five, so it scores `WINDOW_SCORE[my stones] = {0, 1, 12, 150, 2500, …}`.
     The opponent's windows are counted the same way.
   - A window that holds both colors is dead and scores 0.
   - Example: an open three `_XXX_` sits in 3 live windows, but a blocked
     three `OXXX_` sits in only 1, so the open three scores higher with no
     special case.
2. **Fours and tempo.**
   - A window with 4 of my stones has exactly one empty cell that makes five.
   - If it is my turn and I have one → `FORCED_WIN`, because I win next move.
   - If it is the opponent's turn and I have fours on **two different
     cells**, they can only block one → also `FORCED_WIN`.
   - The player to move gets a +25 % bonus, because they act on their threats
     first.
3. **Captures.** Captured pairs are worth more and more as a player gets close
   to 10 stones: 400, 1000, 2500, 7000. Each pair that can be captured right
   now (`X O O _`) counts as a threat, and threats also matter more near 10.
4. The result is *my score − opponent's score*, clamped so it always stays
   below a real `WIN`.

## 8. Back on the main thread: `Game::pollAI()`

On the next frame after `_ready` turns true:

1. `join()` the thread, record the time (shown as the **AI timer**) and add it
   to the average;
2. save the `SearchInfo` for the debug view;
3. check the move against the real board. If it is somehow illegal, play the
   first legal cell instead;
4. if the search was a hint (`startAI(true)`), the move is stored in
   `_suggestion` and drawn as a faded stone with a pulsing ring. Otherwise
   `playMove()` plays it, which goes back to section 4.2.

## 9. Drawing: `Renderer::draw()` (`src/ui/Renderer.cpp`)

- **Menu screen:** `drawMenu`.
- **Game screens:** `drawBoard` and `drawPanel`.
  - `drawBoard` draws the grid, the stones, the debug overlay, a red dot on
    the last move, the hint (faded stone + pulsing ring), and a faded stone under the mouse (or
    a red cross if the move is forbidden).
  - The debug overlay shows the root moves as numbered squares (1 = the AI's
    favorite) and the expected line as purple discs.
  - With Pro / Long Pro, `drawOpeningZone` shades the forbidden square around
    the center.
  - `drawPanel` shows the turn, move count, captures, the AI timer, the
    average time, the debug summary (depth, nodes, score, line), alerts ("Black
    has five, White must capture!", "Forbidden: double-three") and the
    game-over banner.

## 10. The end

- **Quit** in the menu, or closing the window, makes the `while` condition
  false.
- The `Game` object goes out of scope, and `~Game()` calls `stopAI()`: it sets
  `_cancel`, so a running search stops within about 1000 nodes, then joins the
  thread. No thread outlives the game.
- `Audio::shutdown()` frees the sounds and closes the sound card.
- `CloseWindow()` frees raylib's resources, and `main` returns **0**.

## 11. Bonus features

The subject accepts up to 5 bonuses. Each one lives in the UI layer: the
rules (`core/`) and the AI (`ai/`) did not change.

1. **Sound effects** (`src/ui/Audio.*`, key `M`).
   The sounds are not files: `synthesize()` builds them from musical notes at
   start-up. Each note is a sine wave plus a quieter octave, with a 4 ms
   fade-in and an exponential fade-out. The samples go into a raylib `Wave`,
   and `LoadSoundFromWave` turns it into a `Sound`. `Game` calls
   `Audio::play()` when a stone is placed, a pair is captured, the game is won
   or lost, a forbidden cell is clicked, or a button is pressed.
2. **Theme switch** (`src/ui/Theme.*`, key `T`).
   A `Palette` holds every color the Renderer uses. There are three: Blossom
   (pink), Classic (wooden goban) and Midnight (dark). The Renderer never
   writes a color directly. It always asks `Theme::current()`, so changing the
   theme recolors the next frame.
3. **Opening rules** (the bonus the subject suggests). Choose one in the menu:
   - *Standard*: no restriction.
   - *Pro* and *Long Pro*: Black's first stone goes in the center. Black's
     second stone must be at least 3 (Pro) or 4 (Long Pro) intersections
     away from it.
   - *Swap*: the opener places 3 stones (Black, White, Black), then the
     other player chooses a color.

   How it is enforced:
   - `Game::canPlayAt()` = `Board::isLegal()` + the opening restriction. The
     board shows the forbidden zone, and the panel explains the rule.
   - The AI's search only looks near existing stones, so it could never find
     a move "3 away" by itself. `openingAIMove()` handles those opening moves
     instead. It plays the center, then the best cell on the allowed ring
     according to the heuristic, or a fixed 3-stone shape when the AI opens a
     Swap.
   - When the AI is the second player of a Swap, `aiChooseColor()` takes Black
     if the heuristic says White's position is bad.
4. **Undo** (key `U`). `Game` keeps every `UndoInfo` returned by
   `Board::play()` in `_history`, so undoing is `Board::undo(_history.back())`.
   - Against the AI, it keeps undoing until it is your turn again (the AI's
     answer and your move).
   - It works after a game over too, and it cancels a running search first.
   - The move count and the last move are read from `_history`, so they are
     always consistent.
5. **AI difficulty**:
   - Easy, Medium and Hard search to depth 1, 5 and 10.
   - Easy is made to be beaten in about 10 moves: in `pollAI()`, 55 % of its
     moves are replaced by a random nearby candidate (`carelessMove()`).
     Against a strong player (the depth-10 AI) it lost all 16 test games,
     each within 5 to 8 moves.
   - Hints always use the Hard search, whatever the level.
   - Hard is the default and is the level the mandatory part requires
     (depth 10, under 0.5 s).

---

## Defense cheat-sheet

- **Why negamax?** It is Min-Max with one function instead of two, using
  `max(a, b) = -min(-a, -b)`. Each level maximizes `-score(child)`.
- **Why alpha-beta is safe:** it never changes the result. It only skips moves
  that cannot affect the final choice.
- **How depth 10 fits in under 0.5 s:**
  - a narrow, well-ordered beam,
  - iterative deepening, so the best move from the previous depth is tried
    first,
  - a transposition table, so the same position is never searched twice,
  - PVS and killer/history moves.
  - The debug panel shows `depth 10` and the node count for every move.
- **Why the heuristic is fast:** one pass over 96 lines, about 1500 cell
  reads, with no pattern list to match.
- **The rules are tested:**
  - captures and undo,
  - moving into a flank is safe,
  - three stones cannot be captured,
  - every double-three case (open, split, blocked, with capture),
  - five and six in a row,
  - a breakable five, broken and not broken,
  - a win by 10 captures.
