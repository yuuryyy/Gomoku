#include <exception>
#include <iostream>
#include "raylib.h"
#include "ui/Audio.hpp"
#include "ui/Game.hpp"
#include "ui/Renderer.hpp"

// ============================================================================
// Entry point: open the window, then run the classic game loop
//      update the game  ->  draw it  ->  repeat (60 times per second)
// Any exception is caught so the program never crashes: it prints an error
// and closes the window cleanly.
// ============================================================================
int main()
{
    try
    {
        SetTraceLogLevel(LOG_WARNING);        // keep raylib's console output quiet
        SetConfigFlags(FLAG_MSAA_4X_HINT);    // anti-aliasing for smoother stones
        InitWindow(layout::WIN_W, layout::WIN_H, "Gomoku");
        if (!IsWindowReady())
        {
            std::cerr << "Error: could not open a window\n";
            return 1;
        }
        SetTargetFPS(60);
        SetExitKey(KEY_NULL);                 // Esc is handled by Game (back to menu)
        Audio::init();                        // sound effects (silent if no audio device)

        {
            Game game;
            while (!WindowShouldClose() && !game.wantsQuit())
            {
                game.update();                // input, AI results, rules
                BeginDrawing();
                Renderer::draw(game);         // pure drawing, no state change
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
