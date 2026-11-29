#include <exception>
#include <iostream>
#include "raylib.h"
#include "ui/Game.hpp"
#include "ui/Renderer.hpp"

int main() {
    try 
    {
        SetTraceLogLevel(LOG_WARNING);
        SetConfigFlags(FLAG_MSAA_4X_HINT);
        InitWindow(layout::WIN_W, layout::WIN_H, "Gomoku");
        if (!IsWindowReady())
        {
            std::cerr << "Error: could not open a window\n";
            return 1;
        }
        SetTargetFPS(60);
        SetExitKey(KEY_NULL);

        Game game;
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
        std::cerr << "Error: " << e.what() << '\n';
        if (IsWindowReady()) CloseWindow();
        return 1;
    }
    catch (...)
    {
        std::cerr << "Error: unknown failure\n";
        if (IsWindowReady()) CloseWindow();
        return 1;
    }
    return 0;
}
