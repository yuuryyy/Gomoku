#include "ui/Renderer.hpp"
#include "ui/Game.hpp"
#include "ai/Evaluator.hpp"
#include <cmath>
#include <cstdlib>
#include <string>

using namespace layout;

Rectangle layout::menuButton(int i)
{
    return {WIN_W / 2.0f - 170, 300.0f + i * 80, 340, 60};
}

Rectangle layout::panelButton(int i)
{
    return {float(PANEL_X), 590.0f + i * 58, 270, 46};
}

namespace
{
    // ---- Colors: soft pink theme ---------------------------------------------
    const Color BG       = {255, 240, 246, 255};   // blush background
    const Color BOARD    = {252, 208, 224, 255};   // pastel pink board
    const Color BORDER   = {236, 150, 186, 255};   // board frame
    const Color LINE     = {184, 92, 132, 255};    // rose grid lines
    const Color INK      = {96, 42, 76, 255};      // plum text
    const Color QUIET    = {178, 122, 156, 255};   // secondary text
    const Color ACCENT   = {232, 68, 132, 255};    // hot pink (last move, alerts)
    const Color HINT     = {122, 140, 232, 255};   // periwinkle (suggestion)
    const Color GOOD     = {104, 186, 156, 255};   // mint (best AI candidates)
    const Color PV_COL   = {166, 104, 214, 255};   // lavender (expected line)
    const Color BTN      = {255, 222, 236, 255};
    const Color BTN_HOT  = {250, 194, 220, 255};
    const Color DARK     = {70, 34, 64, 255};      // "black" stones: deep plum
    const Color PEARL    = {255, 250, 252, 255};   // "white" stones: pearl

    constexpr float STONE_R   = SPACING * 0.45f;
    constexpr int   BOARD_END = ORIGIN + (N - 1) * SPACING;

    // ---- Small helpers --------------------------------------------------------

    // Pixel center of a board intersection.
    Vector2 pos(int idx)
    {
        return {float(ORIGIN + idxX(idx) * SPACING), float(ORIGIN + idxY(idx) * SPACING)};
    }

    // Board coordinate as players read it: column letter (no I) + row number.
    std::string cellName(int idx)
    {
        const int x = idxX(idx);
        return std::string(1, char('A' + x + (x >= 8 ? 1 : 0))) + std::to_string(N - idxY(idx));
    }

    const char* colorName(Player p)
    {
        return p == Player::Black ? "Black" : "White";
    }

    // Human-readable search score.
    std::string scoreText(int score)
    {
        const int WIN = Evaluator::WIN;
        if (score > WIN - 1000)
            return "win in " + std::to_string(WIN - score) + " plies";
        if (score < -WIN + 1000)
            return "loss in " + std::to_string(WIN + score) + " plies";
        if (std::abs(score) >= Evaluator::FORCED_WIN - 2)
            return score > 0 ? "forced win (four)" : "forced loss (four)";
        return (score > 0 ? "+" : "") + std::to_string(score);
    }

    void textCentered(const char* s, float cx, float y, int size, Color c)
    {
        DrawText(s, int(cx) - MeasureText(s, size) / 2, int(y), size, c);
    }

    void drawStone(Vector2 c, Player p, float alpha)
    {
        if (p == Player::Black)
        {
            DrawCircleV(c, STONE_R, Fade(DARK, alpha));
            DrawCircleV({c.x - STONE_R * 0.3f, c.y - STONE_R * 0.3f}, STONE_R * 0.25f, Fade(BTN_HOT, alpha * 0.45f));
        }
        else
        {
            DrawCircleV(c, STONE_R, Fade(PEARL, alpha));
            DrawCircleLines(int(c.x), int(c.y), STONE_R, Fade(BORDER, alpha));
            DrawCircleV({c.x - STONE_R * 0.3f, c.y - STONE_R * 0.3f}, STONE_R * 0.22f, Fade(BTN, alpha));
        }
    }

    // A small heart centered on c (two circles + a triangle).
    void drawHeart(Vector2 c, float size, Color color)
    {
        const float r = size * 0.5f;
        DrawCircleV({c.x - r * 0.95f, c.y - r * 0.4f}, r, color);
        DrawCircleV({c.x + r * 0.95f, c.y - r * 0.4f}, r, color);
        DrawTriangle({c.x - r * 1.9f, c.y - r * 0.2f}, {c.x, c.y + r * 1.9f}, {c.x + r * 1.9f, c.y - r * 0.2f}, color);
    }

    // Debug overlay markers: a square for root candidates, a disc for the
    // principal variation, each with a number inside.
    void drawTag(Vector2 c, const char* label, Color color, bool square)
    {
        const float r = STONE_R * 0.62f;
        if (square)
            DrawRectangleRounded({c.x - r, c.y - r, 2 * r, 2 * r}, 0.3f, 4, Fade(color, 0.85f));
        else
            DrawCircleV(c, r, Fade(color, 0.85f));
        textCentered(label, c.x, c.y - 7, 14, RAYWHITE);
    }

    void button(Rectangle r, const char* label, bool enabled = true)
    {
        const bool hot = enabled && CheckCollisionPointRec(GetMousePosition(), r);
        DrawRectangleRounded(r, 0.25f, 8, hot ? BTN_HOT : BTN);
        DrawRectangleRoundedLinesEx(r, 0.25f, 8, 1.5f, enabled ? LINE : Fade(LINE, 0.3f));
        textCentered(label, r.x + r.width / 2, r.y + r.height / 2 - 10, 20, enabled ? INK : Fade(INK, 0.3f));
    }

    // ---- Board ------------------------------------------------------------------

    void drawGrid()
    {
        const int pad = SPACING;
        const Rectangle board = {float(ORIGIN - pad), float(ORIGIN - pad),
                                 float(BOARD_END - ORIGIN + 2 * pad), float(BOARD_END - ORIGIN + 2 * pad)};
        DrawRectangleRounded(board, 0.04f, 12, BOARD);
        DrawRectangleRoundedLinesEx(board, 0.04f, 12, 4.0f, BORDER);
        for (int i = 0; i < N; i++)
        {
            const float p = float(ORIGIN + i * SPACING);
            DrawLineEx({float(ORIGIN), p}, {float(BOARD_END), p}, 1.2f, LINE);
            DrawLineEx({p, float(ORIGIN)}, {p, float(BOARD_END)}, 1.2f, LINE);
            const char letter[2] = {char('A' + i + (i >= 8 ? 1 : 0)), '\0'};
            DrawText(letter, int(p) - 4, ORIGIN - pad + 6, 14, LINE);
            DrawText(std::to_string(N - i).c_str(), ORIGIN - pad + 6, int(p) - 7, 14, LINE);
        }
        static const int STARS[3] = {3, 9, 15};
        for (int sy : STARS)
            for (int sx : STARS)
                drawHeart(pos(toIdx(sx, sy)), 6.0f, ACCENT);   // star points as hearts
    }

    // Debug overlay: what the AI looked at during its last search.
    //   squares = candidate moves at the root, numbered by rank (1 = best),
    //             green for the best ones, red for the worst
    //   discs   = principal variation: the moves the AI expects next, in order
    constexpr size_t PV_SHOWN = 6;

    void drawReasoning(const Game& g)
    {
        const Board& b = g.getBoard();
        const SearchInfo& s = g.getLastSearch();

        bool inPv[CELLS] = {};
        for (size_t k = 0; k < s.pv.size() && k < PV_SHOWN; k++)
            inPv[s.pv[k].idx] = true;

        // rank = 1 + number of root moves with a better score
        for (const auto& [move, score] : s.rootScores)
        {
            if (inPv[move.idx] || b.getAt(move.idx) != Player::None)
                continue;
            int rank = 1;
            for (const auto& other : s.rootScores)
                rank += other.second > score;
            const float t = std::fmin(1.0f, (rank - 1) / 8.0f);
            drawTag(pos(move.idx), std::to_string(rank).c_str(), ColorLerp(GOOD, ACCENT, t), true);
        }
        for (size_t k = 0; k < s.pv.size() && k < PV_SHOWN; k++)
            if (b.getAt(s.pv[k].idx) == Player::None)
                drawTag(pos(s.pv[k].idx), std::to_string(k + 1).c_str(), PV_COL, false);
    }

    void drawBoard(const Game& g)
    {
        const Board& b = g.getBoard();
        drawGrid();

        for (int i = 0; i < CELLS; i++)
            if (b.getAt(i) != Player::None)
                drawStone(pos(i), b.getAt(i), 1.0f);

        if (g.showDebug() && g.hasSearched() && !g.isThinking())
            drawReasoning(g);

        if (g.getLastMove() >= 0 && b.getAt(g.getLastMove()) != Player::None)
            DrawCircleV(pos(g.getLastMove()), 4.5f, ACCENT);

        if (g.getSuggestion() >= 0)
            DrawRing(pos(g.getSuggestion()), STONE_R - 3, STONE_R + 1, 0, 360, 32, HINT);

        // Preview of the stone under the mouse, or a red cross on a forbidden cell.
        const int h = g.getHover();
        if (g.humanCanPlay() && h >= 0 && b.getAt(h) == Player::None)
        {
            if (b.isLegal(Move{int16_t(h)}))
                drawStone(pos(h), b.getToMove(), 0.4f);
            else
            {
                const Vector2 c = pos(h);
                const float r = STONE_R * 0.6f;
                DrawLineEx({c.x - r, c.y - r}, {c.x + r, c.y + r}, 3, ACCENT);
                DrawLineEx({c.x - r, c.y + r}, {c.x + r, c.y - r}, 3, ACCENT);
            }
        }
    }

    // ---- Side panel -------------------------------------------------------------

    void drawGameOverBanner(const Game& g, float y)
    {
        std::string title, reason;
        if (g.isDraw())
        {
            title = "Draw!";
            reason = "no legal move left";
        }
        else
        {
            title = std::string(colorName(g.getWinner())) + " wins!";
            reason = g.isWinByCapture() ? "by capture (10 stones)" : "by alignment (5 in a row)";
        }
        const Rectangle r = {float(PANEL_X), y, 270, 100};
        const float cx = r.x + r.width / 2;
        DrawRectangleRounded(r, 0.2f, 8, Fade(ACCENT, 0.08f));
        DrawRectangleRoundedLinesEx(r, 0.2f, 8, 2.0f, ACCENT);
        textCentered(title.c_str(), cx, r.y + 20, 34, ACCENT);
        textCentered(reason.c_str(), cx, r.y + 64, 18, INK);
    }

    // Messages about the rules that the player needs to know right now.
    void drawAlerts(const Game& g, float y)
    {
        const Board& b = g.getBoard();
        const Player next = b.getToMove(), mover = opponent(next);
        const int h = g.getHover();

        if (b.hasFive(mover))
        {
            DrawText(TextFormat("%s has five in a row!", colorName(mover)), PANEL_X, int(y), 20, ACCENT);
            DrawText(TextFormat("%s must capture to break it.", colorName(next)), PANEL_X, int(y) + 24, 18, ACCENT);
            y += 54;
        }
        if (g.humanCanPlay() && h >= 0 && b.getAt(h) == Player::None && !b.isLegal(Move{int16_t(h)}))
        {
            DrawText("Forbidden: double-three", PANEL_X, int(y), 20, ACCENT);
            y += 30;
        }
        if (g.getSuggestion() >= 0)
            DrawText(TextFormat("Suggested move: %s", cellName(g.getSuggestion()).c_str()), PANEL_X, int(y), 20, HINT);
    }

    // AI reasoning summary (toggle with D).
    void drawDebugPanel(const Game& g, int y)
    {
        if (!g.showDebug())
        {
            DrawText("Press D to show the AI reasoning", PANEL_X, y, 16, QUIET);
            return;
        }
        DrawText("AI reasoning (D to hide)", PANEL_X, y, 18, QUIET);
        y += 24;
        if (!g.hasSearched())
        {
            DrawText("no search yet", PANEL_X, y, 18, INK);
            return;
        }
        const SearchInfo& s = g.getLastSearch();
        DrawText(TextFormat("depth %d   nodes %llu", s.depth, (unsigned long long)s.nodes), PANEL_X, y, 18, INK);
        y += 22;
        DrawText(TextFormat("score %s", scoreText(s.score).c_str()), PANEL_X, y, 18, INK);
        y += 22;
        std::string line = "line:";
        for (size_t k = 0; k < s.pv.size() && k < PV_SHOWN; k++)
            line += " " + cellName(s.pv[k].idx);
        DrawText(line.c_str(), PANEL_X, y, 18, PV_COL);
    }

    void drawPanel(const Game& g)
    {
        const Board& b = g.getBoard();
        const int x = PANEL_X;
        int y = ORIGIN - SPACING;

        DrawText("GOMOKU", x, y, 40, INK);
        y += 50;
        if (g.getMode() == Mode::VsAI)
            DrawText(TextFormat("vs AI  -  you play %s", colorName(g.getHuman())), x, y, 18, QUIET);
        else
            DrawText("Two players (hotseat)", x, y, 18, QUIET);
        y += 34;

        if (g.getScreen() == Screen::GameOver)
            DrawText("Game over", x, y, 26, ACCENT);
        else if (g.isThinking() && g.getMode() == Mode::VsAI)
            DrawText("AI is thinking...", x, y, 26, INK);
        else
        {
            DrawText("Turn:", x, y, 26, INK);
            drawStone({float(x + 110), float(y + 13)}, b.getToMove(), 1.0f);
            DrawText(colorName(b.getToMove()), x + 135, y, 26, INK);
        }
        y += 44;

        DrawText(TextFormat("Moves: %d", g.getMoveCount()), x, y, 20, INK);
        if (g.getLastMove() >= 0)
            DrawText(TextFormat("Last: %s", cellName(g.getLastMove()).c_str()), x + 140, y, 20, INK);
        y += 34;

        DrawText("Captured stones", x, y, 18, QUIET);
        y += 22;
        DrawText(TextFormat("Black %d / 10    White %d / 10",
                            b.getCaptures(Player::Black), b.getCaptures(Player::White)), x, y, 20, INK);
        y += 36;

        // The AI timer required by the subject.
        DrawText("AI thinking time", x, y, 18, QUIET);
        y += 22;
        if (g.isThinking())
            DrawText(TextFormat("%.1f ms ...", g.getThinkingMs()), x, y, 34, QUIET);
        else if (!g.hasSearched())
            DrawText("-- ms", x, y, 34, INK);
        else
        {
            const double ms = g.getLastSearch().ms;
            DrawText(TextFormat("%.1f ms", ms), x, y, 34, ms > 500.0 ? ACCENT : INK);
        }
        y += 40;
        if (g.hasSearched())
            DrawText(TextFormat("average %.1f ms", g.getAverageAiMs()), x, y, 18, QUIET);
        y += 34;

        drawDebugPanel(g, y);

        const bool over = g.getScreen() == Screen::GameOver;
        if (over)
            drawGameOverBanner(g, 470);
        else
            drawAlerts(g, 480);

        if (g.getMode() == Mode::Hotseat && !over)
            button(panelButton(0), "Suggest move (S)", g.humanCanPlay());
        button(panelButton(1), over ? "Play again (R)" : "Restart (R)");
        button(panelButton(2), "Menu (Esc)");
    }

    void drawMenu(const Game& g)
    {
        const float cx = WIN_W / 2.0f;
        textCentered("GOMOKU", cx, 120, 80, INK);
        drawHeart({cx - 230, 160}, 22, ACCENT);
        drawHeart({cx + 230, 160}, 22, ACCENT);
        textCentered("19x19  -  five in a row or ten captures", cx, 215, 22, QUIET);

        button(menuButton(0), "Player vs AI");
        button(menuButton(1), g.getHuman() == Player::Black ? "You play: Black (first)" : "You play: White (second)");
        button(menuButton(2), "Two players (hotseat)");
        button(menuButton(3), "Quit (Esc)");

        textCentered("In game:  R restart  -  S suggestion (hotseat)  -  D AI reasoning  -  Esc menu",
                     cx, 640, 18, QUIET);
    }
}

// Rounds the mouse position to the nearest intersection and accepts it only
// if the mouse is within a stone's radius of it.
int Renderer::cellAt(Vector2 m)
{
    const int x = int(std::lround((m.x - ORIGIN) / float(SPACING)));
    const int y = int(std::lround((m.y - ORIGIN) / float(SPACING)));
    if (!inside(x, y))
        return -1;
    const Vector2 c = pos(toIdx(x, y));
    const float dx = m.x - c.x, dy = m.y - c.y;
    if (dx * dx + dy * dy > STONE_R * STONE_R)
        return -1;
    return toIdx(x, y);
}

void Renderer::draw(const Game& g)
{
    ClearBackground(BG);
    if (g.getScreen() == Screen::Menu)
    {
        drawMenu(g);
        return;
    }
    drawBoard(g);
    drawPanel(g);
}
