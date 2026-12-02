#include <exception>
#include <iostream>
#include "raylib.h"
#include "ui/Game.hpp"
#include "ui/Renderer.hpp"

int main() {
    try 
    {
        // Keep normal gameplay quiet and enable smoother window rendering.
        SetTraceLogLevel(LOG_WARNING);//sets log level to reduce console noise
        SetConfigFlags(FLAG_MSAA_4X_HINT);// configure window behavior
        InitWindow(layout::WIN_W, layout::WIN_H, "Gomoku");
        if (!IsWindowReady())
        {
            std::cerr << "Error: could not open a window\n";
            return 1;
        }
        SetTargetFPS(60);
        // Escape is handled by Game so it can return to the menu before quitting.
        SetExitKey(KEY_NULL);//disabling the default exit key so we can handle the input

        Game game;
        // Each frame processes input/state first, then draws the updated game.
        while (!WindowShouldClose() && !game.wantsQuit())
        {
            game.update();
            BeginDrawing();
            Renderer::draw(game);
            EndDrawing();
        }
        CloseWindow();
    }
    catch (const std::exception& e)
    {
        // Report failures and release raylib resources if initialization succeeded.
        std::cerr << "Error: " << e.what() << '\n';
        if (IsWindowReady()) CloseWindow();
        return 1;
    }
    catch (...)
    {
        // Also handle non-standard exceptions without silently exiting.
        std::cerr << "Error: unknown failure\n";
        if (IsWindowReady()) CloseWindow();
        return 1;
    }
    return 0;
}
