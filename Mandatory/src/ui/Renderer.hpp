#pragma once

#include "raylib.h"

class Game;

// ============================================================================
// Renderer: draws a Game with raylib. It never changes the game state.
// ============================================================================

// Screen geometry shared by the Renderer (to draw) and Game (to detect clicks).
namespace layout
{
    constexpr int WIN_W   = 1100;   // window size
    constexpr int WIN_H   = 800;
    constexpr int ORIGIN  = 64;     // pixel position of intersection (0, 0)
    constexpr int SPACING = 37;     // pixels between two intersections
    constexpr int PANEL_X = 790;    // left edge of the side panel

    Rectangle menuButton(int i);    // i-th button of the main menu
    Rectangle panelButton(int i);   // i-th button of the side panel
    Rectangle choiceButton(int i);  // Swap opening: 0 = White, 1 = Black
}

namespace Renderer
{
    // Draws the whole frame for the current screen.
    void draw(const Game& g);

    // Board cell under a mouse position, or -1 if not over an intersection.
    int  cellAt(Vector2 mouse);
}
