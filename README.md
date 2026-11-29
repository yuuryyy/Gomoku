# Gomoku

Gomoku is a graphical C++ implementation of a 19x19 Gomoku game. The project supports player-versus-AI and local hotseat play, stone captures, move suggestions, mouse and keyboard controls, and a raylib-based interface.

The repository also contains the project specification PDF and scaffolding for a future board-search implementation. The current executable uses stub implementations for board and AI code and should be considered a playable/visual prototype rather than a finished Gomoku engine.

## Features

- 19x19 board
- Black and white players
- Five stones in a row to win
- Five captured pairs (10 stones) to win
- Capture of opposing pairs in the `XOOX` pattern
- Player versus AI mode
- Local two-player hotseat mode
- Choice of playing as Black or White in AI mode
- Restart, menu, quit, and game-over controls
- Move highlighting and coordinate labels
- Capture and move information
- AI calculation time and move suggestions
- Background AI worker with the UI remaining responsive

## Game rules implemented

The board implementation is based on these constants in `include/Types.hpp`:

| Rule | Value |
|---|---:|
| Board size | 19x19 |
| Alignment win | 5 stones |
| Capture win | 5 pairs, or 10 stones |

A move captures two adjacent opposing stones when the opponent's stones are between the newly placed stone and another stone owned by the current player. The board searches in eight directions (horizontal, vertical, and diagonals).

The game ends when a player reaches ten captured pairs or connects five stones in a line. If there are no legal cells left, the game is treated as a draw.

## Controls

### Menu

| Action | Control |
|---|---|
| Player versus AI | Click **Player vs AI** |
| Switch human color | Click **You play: Black/White** |
| Hotseat mode | Click **Two players (hotseat)** |
| Quit | Click **Quit** or press `Esc` |

### Playing

| Action | Control |
|---|---|
| Place a stone | Click an intersection on the board |
| Suggest a move in hotseat mode | Press `S` or click **Suggest move** |
| Restart | Press `R` or click **Restart** |
| Return to menu | Press `Esc` or click **Menu** |

The restart button starts a new game in the same mode. In hotseat mode, the suggestion is marked on the board but is not played automatically.

## Repository structure

```text
Gomoku/
├── Makefile
├── README.md
├── .gitignore
├── include/
│   └── Types.hpp
├── src/
│   ├── main.cpp
│   ├── ai/
│   │   ├── MoveGen.hpp
│   │   └── Evaluator.hpp
│   ├── stub/
│   │   ├── ai/
│   │   │   ├── Search.hpp
│   │   │   └── Search.cpp
│   │   └── core/
│   │       ├── Board.hpp
│   │       └── Board.cpp
│   └── ui/
│       ├── Game.hpp
│       ├── Game.cpp
│       ├── Renderer.hpp
│       └── Renderer.cpp
├── Subject/
│   └── en.subject.pdf
└── obj/
```

## File guide

### Build and project metadata

- `Makefile` - Builds C++ sources with C++17, dependency tracking, raylib, and pthread support. It automatically adds the stub board/search sources if the corresponding real `src/core/Board.cpp` or `src/ai/Search.cpp` has not been created.
- `.gitignore` - Excludes build products, object files, logs, temporary files, and editor/cache artifacts.
- `README.md` - Project overview, build instructions, controls, structure, and implementation status.
- `Subject/en.subject.pdf` - The original Gomoku project specification.

### Shared types

`include/Types.hpp` is the central definitions file shared across the UI, board, and AI:

- `Player` - `None`, `Black`, or `White`
- `N` - Board size, currently 19
- `CELLS` - Total board positions
- `WIN_LENGTH` - Alignment required for victory, currently 5
- `WIN_CAPTURES` - Captured pairs required for victory, currently 10
- `Move` - A board index
- `UndoInfo` - Move and capture information used to undo a turn
- `opponent()` - Returns the opposing player
- `toIdx()`, `idxX()`, and `idxY()` - Convert between board coordinates and 1D indexes

### Application entry point

`src/main.cpp` initializes raylib, creates a 1100x800 window, runs the frame loop, updates `Game`, and delegates rendering to `Renderer`. It also enables anti-aliasing, removes the default raylib exit key behavior, targets 60 frames per second, and reports initialization/runtime exceptions to standard error.

### Game state and control

`src/ui/Game.hpp` defines the `Game` class and the `Screen` and `Mode` enumerations:

- `Screen` - Menu, playing, or game-over state
- `Mode` - AI opponent or local hotseat
- `board_` - The current board
- `human_` - Human player's color in AI mode
- `winner_`, `byCapture_`, and `draw_` - End-game state
- `last_` and `suggestion_` - Last played and suggested positions
- `moves_` - Number of moves played
- `worker_`, `thinking_`, and `ready_` - AI worker synchronization

`src/ui/Game.cpp` implements state transitions and input handling. In AI mode, it starts a separate search thread after the human moves and applies the returned move when it becomes ready. Worker results are copied and the worker is joined before board mutation.

The AI search is currently configured for:

- 450 ms time budget
- minimum depth argument of 10
- Threaded background execution

These values are passed to `findBestMove()`, but the stub search does not yet implement them.

### Rendering

`src/ui/Renderer.hpp` declares the shared layout constants and renderer interface. The board starts at `(64, 64)`, has a 37-pixel grid spacing, and leaves a 270-pixel side panel.

`src/ui/Renderer.cpp` draws:

- The wooden board and grid
- Coordinate letters and ranks
- Traditional star points
- Black and white stones
- Last-move and hover indicators
- A move-suggestion ring
- Turn, mode, move count, captures, AI timing, and buttons
- Menu and game-over banners

The code converts mouse coordinates to the nearest board intersection and only accepts clicks near a valid cell.

### Board stub

`src/stub/core/Board.hpp` declares the `Board` class.

`src/stub/core/Board.cpp` provides the active implementation:

- Stores one `Player` per 361-cell array
- Tracks the player to move
- Tracks captures for Black and White
- Plays and undoes moves
- Removes captured pairs
- Detects alignment and capture victories
- Keeps the board hash method as `0` for future search integration

The search-facing board API is already in place even though the full implementation is still identified as a stub.

### Search stub

`src/stub/ai/Search.hpp` declares `SearchInfo` and `findBestMove()`.

`SearchInfo` is designed to contain:

- The best move
- Search score
- Reached depth
- Visited node count
- Search time
- Optional root scores
- Optional principal variation

`src/stub/ai/Search.cpp` provides a placeholder search. It finds:

- An empty intersection next to an occupied cell
- The board center if no near move exists
- Any remaining empty cell as a fallback

It does not currently implement minimax, alpha-beta pruning, iterative deepening, transposition tables, or evaluation. It returns immediately and is selected at random among nearby legal moves.

### Future AI interfaces

These header-only AI definitions describe future or planned integration points:

- `src/ai/MoveGen.hpp` declares `generateMoves()`, which can fill a caller-provided `Move` array.
- `src/ai/Evaluator.hpp` declares an `Evaluator` interface for score-based board assessment and a large win-score constant.

Neither interface currently has an implementation in the repository.

## Build

The project requires:

- A C++17 compiler
- `make`
- raylib development headers and library
- pthread support

The Makefile is configured to locate raylib through Homebrew:

```text
RAYLIB ?= $(shell brew --prefix raylib 2>/dev/null)
```

On macOS with raylib installed through Homebrew:

```sh
make
./Gomoku
```

On Linux, make sure raylib is installed in a location discoverable by the compiler and linker. The Makefile may need `RAYLIB` set explicitly if raylib is not under Homebrew's conventions. For example:

```sh
make RAYLIB=/your/raylib/prefix
./Gomoku
```

If raylib is installed in `/usr`, `pkg-config` can also help determine the prefix and flags:

```sh
pkg-config --cflags --libs raylib
```

## Make targets

| Command | Description |
|---|---|
| `make` / `make all` | Build `Gomoku` |
| `make clean` | Remove object files and dependency files |
| `make fclean` | Remove objects and the executable |
| `make re` | Clean and rebuild |

The build creates `.o` and `.d` files under `obj/`. The `.d` files provide incremental dependency information.

## Current implementation status

The working parts are:

- Full raylib window and frame loop
- Menu and game-screen state
- Mouse hover and stone placement
- Board capture and undo support
- Alignment and capture win detection
- AI/hotseat mode selection
- Renderer and in-game status panel
- Threaded AI call integration
- Random-neighborhood placeholder search

Not yet implemented:

- A complete search engine in `src/ai/Search.cpp`
- Move generation implementation
- Position evaluator implementation
- Real transposition/cache hashing
- Iterative-deepening or alpha-beta search
- Automated tests

The Makefile is prepared to replace the stubs automatically when real implementations are added at:

- `src/core/Board.cpp`
- `src/ai/Search.cpp`

Until those files exist, `src/stub/core/Board.cpp` and `src/stub/ai/Search.cpp` are compiled instead.
