# Gomoku

A 19x19 Gomoku game in C++17 with a Min-Max AI (negamax + alpha-beta pruning)
and a raylib graphical interface.

- **Player vs AI**: you play Black (first) or White.
- **Hotseat**: two humans on the same computer, with an AI move suggestion.
- **Rules**: five or more in a row wins, pair captures (10 captured stones
  win), endgame capture, and the double-three ban.
- **AI**: searches 10 plies deep, usually in well under 0.5 s. The panel shows
  how long each move took and the average time.
- **Debug view** (key `D`): the AI's search depth, node count and score, its
  ranked candidate moves, and the line of play it expects.

To understand how the code runs, read **[WALKTHROUGH.md](WALKTHROUGH.md)**. It
follows the program from `main()` to the last line.

## Build and run

```bash
make
./Gomoku
```

The Makefile has the `all`, `$(NAME)`, `clean`, `fclean` and `re` rules, and
it does not relink. It finds raylib in this order:

1. `lib/raylib/lib/` (a local copy of the headers and library),
2. on macOS, Homebrew (`brew install raylib`),
3. otherwise, it downloads and builds raylib 5.5 into `lib/raylib` with `git`
   the first time you run `make`.

## Controls

| Where    | Action                         | Control                         |
|----------|--------------------------------|---------------------------------|
| Menu     | Play against the AI            | **Player vs AI**                |
| Menu     | Switch your color              | **You play: Black/White**       |
| Menu     | Two players                    | **Two players (hotseat)**       |
| Menu     | Quit                           | **Quit** or `Esc`               |
| Game     | Place a stone                  | Click an intersection           |
| Game     | Suggest a move (hotseat only)  | `S` or **Suggest move**         |
| Game     | Show/hide the AI reasoning     | `D`                             |
| Game     | Restart                        | `R` or **Restart**              |
| Game     | Back to the menu               | `Esc` or **Menu**               |

A red cross under the mouse marks a forbidden move (double-three).

## Project layout

```text
Mandatory/
├── include/Types.hpp      shared constants and types (Player, Move, UndoInfo)
└── src/
    ├── main.cpp           window + game loop
    ├── core/Board.*       the rules: captures, double-three, five, endgame capture
    ├── ai/Evaluator.*     the heuristic (scores a position)
    ├── ai/MoveGen.*       candidate moves + move ordering
    ├── ai/Search.*        negamax, alpha-beta, iterative deepening, transposition table
    └── ui/Game.*          match state, input, background AI thread
        ui/Renderer.*      drawing (board, panel, menu, debug overlay)
```

The modules depend on each other in one direction only:
`ui → ai → core → Types`. The board knows nothing about the AI, and the AI
knows nothing about the window.
