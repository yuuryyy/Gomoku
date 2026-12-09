#pragma once

#include "raylib.h"

// ============================================================================
// Theme: the color palettes of the interface (bonus).
// The Renderer never uses a color directly: it asks Theme::current(), so
// switching the theme (key T) recolors everything on the next frame.
// ============================================================================

struct Palette
{
    const char* name;
    Color       bg;         // window background
    Color       board;      // goban
    Color       border;     // goban frame, outline of the light stones
    Color       line;       // grid lines and coordinates
    Color       ink;        // main text
    Color       quiet;      // secondary text
    Color       accent;     // last move, alerts, game over
    Color       hint;       // suggested move
    Color       good;       // best AI candidates (debug view)
    Color       pv;         // the line the AI expects (debug view)
    Color       button;
    Color       buttonHot;  // button under the mouse
    Color       dark;       // "black" stones
    Color       darkShine;  // reflection on the dark stones
    Color       light;      // "white" stones
    bool        hearts;     // star points drawn as hearts instead of dots
};

namespace Theme
{
    const Palette&  current();
    void            next();      // cycle to the next palette (key T)
}
