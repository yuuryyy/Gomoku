#pragma once

#include "raylib.h"

class Game;

// Shared screen geometry: board coordinates, panel, and buttons use these values.
namespace layout {
    constexpr int WIN_W   = 1100;
    constexpr int WIN_H   = 800;
    constexpr int ORIGIN  = 64;
    constexpr int SPACING = 37;
    constexpr int PANEL_X = 790;

    inline Rectangle menuButton(int i)  { return {WIN_W / 2.0f - 170, 300.0f + i * 80, 340, 60}; }
    inline Rectangle panelButton(int i) { return {float(PANEL_X), 590.0f + i * 58, 270, 46}; }
}

namespace Renderer {
    // Draw the current screen and map a mouse position to a nearby board cell.
    void draw(const Game& g);
    int cellAt(Vector2 mouse);
}
