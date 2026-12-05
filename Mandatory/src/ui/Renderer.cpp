#include "ui/Renderer.hpp"
#include "ui/Game.hpp"
#include <cmath>
#include <string>

using namespace layout;

Rectangle layout::menuButton(int i) {
    return {WIN_W / 2.0f - 170, 300.0f + i * 80, 340, 60};
}

Rectangle layout::panelButton(int i) {
    return {float(PANEL_X), 590.0f + i * 58, 270, 46};
}

namespace {

const Color BG      = {245, 240, 230, 255};
const Color WOOD    = {222, 184, 135, 255};
const Color LINE    = {60, 40, 20, 255};
const Color INK     = {30, 30, 30, 255};
const Color QUIET   = {110, 105, 95, 255};
const Color ACCENT  = {200, 60, 40, 255};
const Color HINT    = {40, 120, 200, 255};
const Color BTN     = {225, 215, 195, 255};
const Color BTN_HOT = {205, 190, 160, 255};

constexpr float STONE_R = SPACING * 0.45f;
constexpr int BOARD_END = ORIGIN + (N - 1) * SPACING;

// Convert a flat board index into the pixel center of its intersection.
Vector2 pos(int idx) {
    return {float(ORIGIN + idxX(idx) * SPACING), float(ORIGIN + idxY(idx) * SPACING)};
}

// Convert an index to the displayed Go-style coordinate (I is omitted).
std::string cellName(int idx) {
    const int x = idxX(idx);
    return std::string(1, char('A' + x + (x >= 8 ? 1 : 0))) + std::to_string(N - idxY(idx));
}

const char* colorName(Player p) { return p == Player::Black ? "Black" : "White"; }

// Draw a stone with optional transparency, used for hover previews too.
void drawStone(Vector2 c, Player p, float alpha) {
    if (p == Player::Black) {
        DrawCircleV(c, STONE_R, Fade(BLACK, alpha));
        DrawCircleV({c.x - STONE_R * 0.3f, c.y - STONE_R * 0.3f}, STONE_R * 0.25f, Fade(GRAY, alpha * 0.5f));
    } else {
        DrawCircleV(c, STONE_R, Fade(RAYWHITE, alpha));
        DrawCircleLines(int(c.x), int(c.y), STONE_R, Fade(DARKGRAY, alpha));
    }
}

// Center a label horizontally around cx.
void textCentered(const char* s, float cx, float y, int size, Color c) {
    DrawText(s, int(cx) - MeasureText(s, size) / 2, int(y), size, c);
}

// Draw a reusable button, changing its appearance on hover or when disabled.
void button(Rectangle r, const char* label, bool enabled = true) {
    const bool hot = enabled && CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRounded(r, 0.25f, 8, hot ? BTN_HOT : BTN);
    DrawRectangleRoundedLinesEx(r, 0.25f, 8, 1.5f, enabled ? LINE : Fade(LINE, 0.3f));
    textCentered(label, r.x + r.width / 2, r.y + r.height / 2 - 10, 20, enabled ? INK : Fade(INK, 0.3f));
}

void drawBoard(const Game& g) {
    const int pad = SPACING;
    DrawRectangle(ORIGIN - pad, ORIGIN - pad, BOARD_END - ORIGIN + 2 * pad, BOARD_END - ORIGIN + 2 * pad, WOOD);

    // Draw grid lines and coordinates over the board background.
    for (int i = 0; i < N; i++) {
        const float p = float(ORIGIN + i * SPACING);
        DrawLineEx({float(ORIGIN), p}, {float(BOARD_END), p}, 1.2f, LINE);
        DrawLineEx({p, float(ORIGIN)}, {p, float(BOARD_END)}, 1.2f, LINE);
        const char letter[2] = {char('A' + i + (i >= 8 ? 1 : 0)), '\0'};
        DrawText(letter, int(p) - 4, ORIGIN - pad + 6, 14, LINE);
        DrawText(std::to_string(N - i).c_str(), ORIGIN - pad + 6, int(p) - 7, 14, LINE);
    }
    // Star points mark the standard 19x19 board reference intersections.
    static const int STARS[3] = {3, 9, 15};
    for (int sy : STARS)
        for (int sx : STARS)
            DrawCircleV(pos(toIdx(sx, sy)), 4.0f, LINE);

    // Draw occupied cells, then overlays that identify recent/suggested moves.
    const Board& b = g.getboard();
    for (int i = 0; i < CELLS; i++)
        if (b.getAt(i) != Player::None)
            drawStone(pos(i), b.getAt(i), 1.0f);

    if (g.getlastMove() >= 0 && b.getAt(g.getlastMove()) != Player::None)
        DrawCircleV(pos(g.getlastMove()), 4.5f, ACCENT);

    if (g.getsuggestion() >= 0) {
        DrawRing(pos(g.getsuggestion()), STONE_R - 3, STONE_R + 1, 0, 360, 32, HINT);
    }

    if (g.humanCanPlay() && g.gethover() >= 0 && b.isLegal(Move{int16_t(g.gethover())}))
        drawStone(pos(g.gethover()), b.getToMove(), 0.4f);
}

void drawBanner(const Game& g) {
    std::string title, reason;
    if (g.getisDraw()) {
        title = "Draw!";
        reason = "the board is full";
    } else {
        title = std::string(colorName(g.getwinner())) + " wins!";
        reason = g.getbyCapture() ? "by capture (10 stones)" : "by alignment (5 in a row)";
    }
    const Rectangle r = {float(PANEL_X), 440, 270, 100};
    const float cx = r.x + r.width / 2;
    DrawRectangleRounded(r, 0.2f, 8, Fade(ACCENT, 0.08f));
    DrawRectangleRoundedLinesEx(r, 0.2f, 8, 2.0f, ACCENT);
    textCentered(title.c_str(), cx, r.y + 20, 34, ACCENT);
    textCentered(reason.c_str(), cx, r.y + 64, 18, INK);
}

void drawPanel(const Game& g) {
    const Board& b = g.getboard();
    const int x = PANEL_X;
    int y = ORIGIN - SPACING;

    DrawText("GOMOKU", x, y, 40, INK);
    y += 50;
    if (g.getmode() == Mode::VsAI)
        DrawText(TextFormat("vs AI  -  you play %s", colorName(g.gethuman())), x, y, 18, QUIET);
    else
        DrawText("Two players (hotseat)", x, y, 18, QUIET);
    y += 44;

    // The panel content depends on whether the match is active, over, or searching.
    if (g.getScreen() == Screen::GameOver) {
        DrawText("Game over", x, y, 26, ACCENT);
    } else if (g.getthinking() && g.getmode() == Mode::VsAI) {
        DrawText("AI is thinking...", x, y, 26, INK);
    } else {
        DrawText("Turn:", x, y, 26, INK);
        drawStone({float(x + 110), float(y + 13)}, b.getToMove(), 1.0f);
        DrawText(colorName(b.getToMove()), x + 135, y, 26, INK);
    }
    y += 54;

    DrawText(TextFormat("Moves: %d", g.getmoves()), x, y, 22, INK);
    if (g.getlastMove() >= 0)
        DrawText(TextFormat("Last: %s", cellName(g.getlastMove()).c_str()), x + 140, y, 22, INK);
    y += 40;

    DrawText("Captured stones", x, y, 20, QUIET);
    y += 28;
    DrawText(TextFormat("Black %d / 10    White %d / 10",
                        b.getCaptures(Player::Black), b.getCaptures(Player::White)), x, y, 20, INK);
    y += 48;

    DrawText("AI thinking time", x, y, 20, QUIET);
    y += 28;
    if (g.getthinking())
        DrawText(TextFormat("%.1f ms ...", g.getthinkingMs()), x, y, 34, QUIET);
    else if (g.getaiMs() < 0)
        DrawText("-- ms", x, y, 34, INK);
    else
        DrawText(TextFormat("%.1f ms", g.getaiMs()), x, y, 34, g.getaiMs() > 500.0 ? ACCENT : INK);
    y += 56;

    if (g.getsuggestion() >= 0)
        DrawText(TextFormat("Suggested move: %s", cellName(g.getsuggestion()).c_str()), x, y, 20, HINT);

    const bool over = g.getScreen() == Screen::GameOver;
    if (g.getmode() == Mode::Hotseat && !over)
        button(panelButton(0), "Suggest move (S)", g.humanCanPlay());
    button(panelButton(1), over ? "Play again (R)" : "Restart (R)");
    button(panelButton(2), "Menu (Esc)");
}

void drawMenu(const Game& g) {
    const float cx = WIN_W / 2.0f;
    textCentered("GOMOKU", cx, 120, 80, INK);
    textCentered("19x19  -  five in a row or ten captures", cx, 215, 22, QUIET);

    button(menuButton(0), "Player vs AI");
    button(menuButton(1), g.gethuman() == Player::Black ? "You play: Black (first)" : "You play: White (second)");
    button(menuButton(2), "Two players (hotseat)");
    button(menuButton(3), "Quit (Esc)");
}

}

int Renderer::cellAt(Vector2 m) {
    // Round to the nearest grid coordinate, then reject points too far from it.
    const int x = int(std::lround((m.x - ORIGIN) / float(SPACING)));
    const int y = int(std::lround((m.y - ORIGIN) / float(SPACING)));
    if (x < 0 || x >= N || y < 0 || y >= N)
        return -1;
    const Vector2 c = pos(toIdx(x, y));
    const float dx = m.x - c.x, dy = m.y - c.y;
    if (dx * dx + dy * dy > STONE_R * STONE_R)
        return -1;
    return toIdx(x, y);
}

void Renderer::draw(const Game& g) {
    ClearBackground(BG);
    // The menu replaces the board/panel; active games share the same play layout.
    if (g.getScreen() == Screen::Menu) {
        drawMenu(g);
        return;
    }
    drawBoard(g);
    drawPanel(g);
    if (g.getScreen() == Screen::GameOver)
        drawBanner(g);
}
