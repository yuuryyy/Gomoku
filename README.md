# Gomoku

A 19x19 Gomoku game in C++17 with a Min-Max AI (minimax + alpha-beta pruning)
and a raylib graphical interface.

- **Player vs AI**: you play Black (first) or White.
- **Hotseat**: two humans on the same computer.
- **Hint button** (key `S`, both modes): the AI shows where the current
  player should play (a faded stone with a pulsing ring). Click again to hide it.
  Each player gets 3 hints per game by default (5 or unlimited in the menu);
  the button shows how many are left.
- **Rules**: five or more in a row wins, pair captures (10 captured stones
  win), endgame capture, and the double-three ban.
- **AI**: searches 10 plies deep, usually in well under 0.5 s. The panel shows
  how long each move took and the average time.
- **Debug view** (key `D`): the AI's search depth, node count and score, its
  ranked candidate moves, and the line of play it expects.

### Bonus

1. **Sound effects** (`M` to mute): placing a stone, captures, win/loss,
   forbidden moves, buttons. They are synthesized in code, so there are no
   asset files.
2. **Theme switch** (`T`): Blossom (pink), Classic (wood) or Midnight (dark).
3. **Opening rules**: Standard, Pro, Long Pro or Swap, chosen in the menu.
4. **Undo** (`U`): against the AI, it takes back your move and the AI's answer.
5. **AI difficulty**: Easy (1 move ahead and often careless, so it can be
   beaten in about 10 moves), Medium (depth 5) or Hard (depth 10, the
   default).

To understand how the code runs, read **[WALKTHROUGH.md](WALKTHROUGH.md)**. It
follows the program from `main()` to the last line.

## Build and run

```bash
make
./Gomoku
```

The Makefile has the `all`, `$(NAME)`, `clean`, `fclean` and `re` rules, and
it does not relink. It finds raylib in this order:

1. on macOS, Homebrew (`brew install raylib`),
2. `lib/raylib/lib/` (the Linux x86-64 copy stored in the repository),
3. otherwise, it downloads and builds raylib 5.5 into `lib/raylib` with `git`
   the first time you run `make`.

The window opens at 90 % of the screen and can be resized freely: the game
is scaled to fit, keeping its proportions.

## Controls

| Where    | Action                         | Control                         |
|----------|--------------------------------|---------------------------------|
| Menu     | Play against the AI            | **Player vs AI**                |
| Menu     | Switch your color              | **You play: Black/White**       |
| Menu     | Two players                    | **Two players (hotseat)**       |
| Menu     | AI level                       | **AI: Easy/Medium/Hard**        |
| Menu     | Opening rule                   | **Opening: Standard/Pro/...**   |
| Menu     | Hints per player               | **Hints: 3 / 5 / unlimited**    |
| Menu     | Quit                           | **Quit** or `Esc`               |
| Game     | Place a stone                  | Click an intersection           |
| Game     | Show/hide a hint               | `S` or **Hint**                 |
| Game     | Take back a move               | `U` or **Undo**                 |
| Game     | Swap: choose your color        | `W` / `B` or the buttons        |
| Anywhere | Change the theme               | `T`                             |
| Anywhere | Sound on/off                   | `M`                             |
| Anywhere | Full screen on/off             | `F` or `F11`                    |
| Game     | Show/hide the AI reasoning     | `D`                             |
| Game     | Restart                        | `R` or **Restart**              |
| Game     | Back to the menu               | `Esc` or **Menu**               |

A red cross under the mouse marks a forbidden move (a double-three, or a cell
that the opening rule does not allow).

## Project layout

```text
Mandatory/
├── include/Types.hpp      shared constants and types (Player, Move, UndoInfo)
└── src/
    ├── main.cpp           window + game loop
    ├── core/Board.*       the rules: captures, double-three, five, endgame capture
    ├── ai/Evaluator.*     the heuristic (scores a position)
    ├── ai/MoveGen.*       candidate moves + move ordering
    ├── ai/Search.*        minimax, alpha-beta, iterative deepening, transposition table
    └── ui/Game.*          match state, input, background AI thread, opening rules, undo
        ui/Renderer.*      drawing (board, panel, menu, debug overlay)
        ui/Theme.*         color palettes (bonus)
        ui/Audio.*         synthesized sound effects (bonus)
```

The modules depend on each other in one direction only:
`ui → ai → core → Types`. The board knows nothing about the AI, and the AI
knows nothing about the window.
