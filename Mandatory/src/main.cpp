#include <algorithm>
#include <exception>
#include <iostream>
#include "raylib.h"
#include "rlgl.h"
#include "ui/Audio.hpp"
#include "ui/Game.hpp"
#include "ui/Renderer.hpp"

// ============================================================================
// Window size
// The whole interface is designed for a 1100 x 800 "virtual" screen (see
// layout:: in Renderer.hpp). Each frame, a 2D camera zooms that virtual
// screen to fill the real window while keeping its proportions; the unused
// side bands just show the background color. The mouse gets the inverse
// transformation, so the game code never needs to know the real window size.
//
// Drawing is set up in real pixels (the framebuffer), every frame. On Retina
// Macs raylib's own screen size can switch between points and pixels after
// a resize, so we do not rely on it for drawing.
// ============================================================================
namespace
{
    // Draw in framebuffer pixels: (0, 0) top-left, (width, height) bottom-right.
    void usePixelCoordinates(int width, int height)
    {
        rlDrawRenderBatchActive();
        rlViewport(0, 0, width, height);
        rlMatrixMode(RL_PROJECTION);
        rlLoadIdentity();
        rlOrtho(0, width, height, 0, 0.0, 1.0);
        rlMatrixMode(RL_MODELVIEW);
        rlLoadIdentity();
    }

    // Camera that maps the virtual screen onto the window, centered.
    Camera2D fitToWindow()
    {
        const float pw = float(GetRenderWidth()), ph = float(GetRenderHeight());   // pixels
        const float scale = std::min(pw / layout::WIN_W, ph / layout::WIN_H);
        const float offsetX = (pw - layout::WIN_W * scale) / 2;
        const float offsetY = (ph - layout::WIN_H * scale) / 2;

        // The mouse is reported in window points; a Retina screen has 2 pixels
        // per point. GetMousePosition() returns (position + offset) * scale.
        const float pixelsPerPoint = GetScreenWidth() > 0 ? pw / GetScreenWidth() : 1.0f;
        SetMouseOffset(-int(offsetX / pixelsPerPoint), -int(offsetY / pixelsPerPoint));
        SetMouseScale(pixelsPerPoint / scale, pixelsPerPoint / scale);

        Camera2D camera = {};
        camera.offset = {offsetX, offsetY};
        camera.zoom = scale;
        return camera;
    }

    // Opens the window as big as the screen allows (90 % of it), centered.
    void sizeToMonitor()
    {
        const int monitor = GetCurrentMonitor();
        const float scale = std::min(GetMonitorWidth(monitor) * 0.9f / layout::WIN_W,
                                     GetMonitorHeight(monitor) * 0.9f / layout::WIN_H);
        if (scale <= 0)
            return;   // unknown monitor size: keep 1100 x 800
        const int w = int(layout::WIN_W * scale), h = int(layout::WIN_H * scale);
        SetWindowSize(w, h);
        SetWindowPosition((GetMonitorWidth(monitor) - w) / 2, (GetMonitorHeight(monitor) - h) / 2);
    }
}

// ============================================================================
// Entry point: open the window, then run the classic game loop
//      update the game  ->  draw it  ->  repeat (60 times per second)
// The window can be resized freely, and F (or F11) switches to full screen.
// Any exception is caught so the program never crashes: it prints an error
// and closes the window cleanly.
// ============================================================================
int main()
{
    try
    {
        SetTraceLogLevel(LOG_WARNING);        // keep raylib's console output quiet
        SetConfigFlags(FLAG_MSAA_4X_HINT      // anti-aliasing for smoother stones
                       | FLAG_WINDOW_RESIZABLE
                       | FLAG_WINDOW_HIGHDPI); // full resolution on Retina screens
        InitWindow(layout::WIN_W, layout::WIN_H, "Gomoku");
        if (!IsWindowReady())
        {
            std::cerr << "Error: could not open a window\n";
            return 1;
        }
        SetWindowMinSize(layout::WIN_W / 2, layout::WIN_H / 2);
        sizeToMonitor();
        SetTargetFPS(60);
        SetExitKey(KEY_NULL);                 // Esc is handled by Game (back to menu)
        Audio::init();                        // sound effects (silent if no audio device)

        {
            Game game;
            while (!WindowShouldClose() && !game.wantsQuit())
            {
                if (IsKeyPressed(KEY_F) || IsKeyPressed(KEY_F11))
                    ToggleBorderlessWindowed();   // full screen on/off
                const Camera2D camera = fitToWindow();
                game.update();                // input, AI results, rules
                BeginDrawing();
                usePixelCoordinates(GetRenderWidth(), GetRenderHeight());
                BeginMode2D(camera);          // draw the 1100 x 800 design, zoomed
                Renderer::draw(game);         // pure drawing, no state change
                EndMode2D();
                EndDrawing();
            }
        }                                     // Game destroyed here: AI thread joined
        Audio::shutdown();
        CloseWindow();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        Audio::shutdown();
        if (IsWindowReady())
            CloseWindow();
        return 1;
    }
    catch (...)
    {
        std::cerr << "Error: unknown failure\n";
        Audio::shutdown();
        if (IsWindowReady())
            CloseWindow();
        return 1;
    }
    return 0;
}
