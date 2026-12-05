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

    Rectangle menuButton(int i);
    Rectangle panelButton(int i);
}

namespace Renderer {
    // Draw the current screen and map a mouse position to a nearby board cell.
    void draw(const Game& g);
    int cellAt(Vector2 mouse);
}
