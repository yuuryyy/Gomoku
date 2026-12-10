#include "ui/Renderer.hpp"
#include "ui/Game.hpp"
#include "ui/Audio.hpp"
#include "ui/Theme.hpp"
#include "ai/Evaluator.hpp"
#include <cmath>
#include <cstdlib>
#include <string>

using namespace layout;

// Menu: 2 "play" buttons, 6 settings, then Quit, with a gap between groups.
Rectangle layout::menuButton(int i)
{
    const float gap = (i >= 2 ? 12.0f : 0.0f) + (i >= 8 ? 12.0f : 0.0f);
    return {WIN_W / 2.0f - 170, 230.0f + i * 52 + gap, 340, 44};
}

// Panel: a 2 x 2 grid (Suggest, Undo / Restart, Menu).
Rectangle layout::panelButton(int i)
{
    return {float(PANEL_X + (i % 2) * 140), 650.0f + (i / 2) * 56, 130, 46};
}

// Swap: "Play White" / "Play Black".
Rectangle layout::choiceButton(int i)
{
    return {float(PANEL_X + i * 140), 540.0f, 130, 46};
}

namespace
{
    // All colors come from the current theme (key T).
    const Palette& T() { return Theme::current(); }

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
            DrawCircleV(c, STONE_R, Fade(T().dark, alpha));
            DrawCircleV({c.x - STONE_R * 0.3f, c.y - STONE_R * 0.3f}, STONE_R * 0.25f, Fade(T().darkShine, alpha * 0.45f));
        }
        else
        {
            DrawCircleV(c, STONE_R, Fade(T().light, alpha));
            DrawCircleLines(int(c.x), int(c.y), STONE_R, Fade(T().border, alpha));
            DrawCircleV({c.x - STONE_R * 0.3f, c.y - STONE_R * 0.3f}, STONE_R * 0.22f, Fade(WHITE, alpha));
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
        DrawRectangleRounded(r, 0.25f, 8, hot ? T().buttonHot : T().button);
        DrawRectangleRoundedLinesEx(r, 0.25f, 8, 1.5f, enabled ? T().line : Fade(T().line, 0.3f));
        textCentered(label, r.x + r.width / 2, r.y + r.height / 2 - 10, 20, enabled ? T().ink : Fade(T().ink, 0.3f));
    }

    // ---- Board ------------------------------------------------------------------

    void drawGrid()
    {
        const int pad = SPACING;
        const Rectangle board = {float(ORIGIN - pad), float(ORIGIN - pad),
                                 float(BOARD_END - ORIGIN + 2 * pad), float(BOARD_END - ORIGIN + 2 * pad)};
        DrawRectangleRounded(board, 0.04f, 12, T().board);
        DrawRectangleRoundedLinesEx(board, 0.04f, 12, 4.0f, T().border);
        for (int i = 0; i < N; i++)
        {
            const float p = float(ORIGIN + i * SPACING);
            DrawLineEx({float(ORIGIN), p}, {float(BOARD_END), p}, 1.2f, T().line);
            DrawLineEx({p, float(ORIGIN)}, {p, float(BOARD_END)}, 1.2f, T().line);
            const char letter[2] = {char('A' + i + (i >= 8 ? 1 : 0)), '\0'};
            DrawText(letter, int(p) - 4, ORIGIN - pad + 6, 14, T().line);
            DrawText(std::to_string(N - i).c_str(), ORIGIN - pad + 6, int(p) - 7, 14, T().line);
        }
        static const int STARS[3] = {3, 9, 15};
        for (int sy : STARS)
            for (int sx : STARS)
            {
                if (T().hearts)
                    drawHeart(pos(toIdx(sx, sy)), 6.0f, T().accent);   // star points as hearts
                else
                    DrawCircleV(pos(toIdx(sx, sy)), 4.0f, T().line);
            }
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
        const int hint = g.getSuggestion();   // the hint is drawn there instead

        // rank = 1 + number of root moves with a better score
        for (const auto& [move, score] : s.rootScores)
        {
            if (inPv[move.idx] || move.idx == hint || b.getAt(move.idx) != Player::None)
                continue;
            int rank = 1;
            for (const auto& other : s.rootScores)
                rank += other.second > score;
            const float t = std::fmin(1.0f, (rank - 1) / 8.0f);
            drawTag(pos(move.idx), std::to_string(rank).c_str(), ColorLerp(T().good, T().accent, t), true);
        }
        for (size_t k = 0; k < s.pv.size() && k < PV_SHOWN; k++)
            if (b.getAt(s.pv[k].idx) == Player::None && s.pv[k].idx != hint)
                drawTag(pos(s.pv[k].idx), std::to_string(k + 1).c_str(), T().pv, false);
    }

    // Pro / Long Pro: show where the opening rule allows Black to play.
    void drawOpeningZone(const Game& g)
    {
        const Opening o = g.getOpening();
        if (!g.humanCanPlay() || (o != Opening::Pro && o != Opening::LongPro))
            return;
        const Vector2 center = pos(toIdx(N / 2, N / 2));
        if (g.getMoveCount() == 0)
            DrawRing(center, STONE_R - 3, STONE_R + 1, 0, 360, 32, T().hint);   // play here
        else if (g.getMoveCount() == 2)
        {
            // Forbidden square: every cell closer than 3 (or 4) to the center.
            const float half = ((o == Opening::LongPro ? 4 : 3) - 0.5f) * SPACING;
            const Rectangle zone = {center.x - half, center.y - half, 2 * half, 2 * half};
            DrawRectangleRec(zone, Fade(T().accent, 0.10f));
            DrawRectangleLinesEx(zone, 2.0f, Fade(T().accent, 0.6f));
        }
    }

    void drawBoard(const Game& g)
    {
        const Board& b = g.getBoard();
        drawGrid();
        drawOpeningZone(g);

        for (int i = 0; i < CELLS; i++)
            if (b.getAt(i) != Player::None)
                drawStone(pos(i), b.getAt(i), 1.0f);

        if (g.showDebug() && g.hasSearched() && !g.isThinking())
            drawReasoning(g);

        if (g.getLastMove() >= 0 && b.getAt(g.getLastMove()) != Player::None)
            DrawCircleV(pos(g.getLastMove()), 4.5f, T().accent);

        // Hint: a faded stone of the player's color where they should play,
        // circled by a pulsing ring so it is easy to spot.
        if (g.getSuggestion() >= 0)
        {
            const Vector2 c = pos(g.getSuggestion());
            const float pulse = 3.0f * std::sin(float(GetTime()) * 5.0f);
            drawStone(c, b.getToMove(), 0.7f);
            DrawRing(c, STONE_R + 1 + pulse, STONE_R + 4 + pulse, 0, 360, 40, T().hint);
        }

        // Preview of the stone under the mouse, or a red cross on a forbidden cell.
        const int h = g.getHover();
        if (g.humanCanPlay() && h >= 0 && b.getAt(h) == Player::None)
        {
            if (g.canPlayAt(h))
                drawStone(pos(h), b.getToMove(), 0.4f);
            else
            {
                const Vector2 c = pos(h);
                const float r = STONE_R * 0.6f;
                DrawLineEx({c.x - r, c.y - r}, {c.x + r, c.y + r}, 3, T().accent);
                DrawLineEx({c.x - r, c.y + r}, {c.x + r, c.y - r}, 3, T().accent);
            }
        }
    }

    // ---- Side panel -------------------------------------------------------------

    const char* difficultyName(Difficulty d)
    {
        static const char* NAMES[] = {"Easy", "Medium", "Hard"};
        return NAMES[int(d)];
    }

    const char* difficultyDepth(Difficulty d)
    {
        static const char* DEPTHS[] = {"beatable", "depth 5", "depth 10"};
        return DEPTHS[int(d)];
    }

    const char* openingName(Opening o)
    {
        static const char* NAMES[] = {"Standard", "Pro", "Long Pro", "Swap"};
        return NAMES[int(o)];
    }

    // One line explaining the selected opening (shown in the menu).
    const char* openingRule(Opening o)
    {
        static const char* RULES[] = {
            "Standard: no restriction, Black plays first",
            "Pro: Black opens in the center, its 2nd stone 3+ away",
            "Long Pro: Black opens in the center, its 2nd stone 4+ away",
            "Swap: the opener places B, W, B, the other player picks a color",
        };
        return RULES[int(o)];
    }

    // Swap in hotseat: which player (1 = the opener) has this color.
    const char* playerOf(const Game& g, Player color)
    {
        const bool openerIsBlack = !g.isSwapped();
        return (color == Player::Black) == openerIsBlack ? "P1" : "P2";
    }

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
        DrawRectangleRounded(r, 0.2f, 8, Fade(T().accent, 0.08f));
        DrawRectangleRoundedLinesEx(r, 0.2f, 8, 2.0f, T().accent);
        textCentered(title.c_str(), cx, r.y + 20, 34, T().accent);
        textCentered(reason.c_str(), cx, r.y + 64, 18, T().ink);
    }

    // Messages about the rules that the player needs to know right now.
    void drawAlerts(const Game& g, float y)
    {
        const Board& b = g.getBoard();
        const Player next = b.getToMove(), mover = opponent(next);
        const int h = g.getHover();

        if (b.hasFive(mover))
        {
            DrawText(TextFormat("%s has five in a row!", colorName(mover)), PANEL_X, int(y), 20, T().accent);
            DrawText(TextFormat("%s must capture to break it.", colorName(next)), PANEL_X, int(y) + 24, 18, T().accent);
            y += 54;
        }
        if (g.openingHint())
        {
            DrawText(g.openingHint(), PANEL_X, int(y), 18, T().hint);
            y += 28;
        }
        if (g.humanCanPlay() && h >= 0 && b.getAt(h) == Player::None && !b.isLegal(Move{int16_t(h)}))
        {
            DrawText("Forbidden: double-three", PANEL_X, int(y), 20, T().accent);
            y += 30;
        }
        if (g.getSuggestion() >= 0)
            DrawText(TextFormat("Hint: play %s", cellName(g.getSuggestion()).c_str()), PANEL_X, int(y), 22, T().hint);

        if (g.humanChoosesColor())
        {
            button(choiceButton(0), "White (W)");
            button(choiceButton(1), "Black (B)");
        }
    }

    // AI reasoning summary (toggle with D).
    void drawDebugPanel(const Game& g, int y)
    {
        if (!g.showDebug())
        {
            DrawText("Press D to show the AI reasoning", PANEL_X, y, 16, T().quiet);
            return;
        }
        DrawText("AI reasoning (D to hide)", PANEL_X, y, 18, T().quiet);
        y += 24;
        if (!g.hasSearched())
        {
            DrawText("no search yet", PANEL_X, y, 18, T().ink);
            return;
        }
        const SearchInfo& s = g.getLastSearch();
        DrawText(TextFormat("depth %d   nodes %llu", s.depth, (unsigned long long)s.nodes), PANEL_X, y, 18, T().ink);
        y += 22;
        DrawText(TextFormat("score %s", scoreText(s.score).c_str()), PANEL_X, y, 18, T().ink);
        y += 22;
        std::string line = "line:";
        for (size_t k = 0; k < s.pv.size() && k < PV_SHOWN; k++)
            line += " " + cellName(s.pv[k].idx);
        DrawText(line.c_str(), PANEL_X, y, 18, T().pv);
    }

    void drawPanel(const Game& g)
    {
        const Board& b = g.getBoard();
        const bool swapHotseat = g.getMode() == Mode::Hotseat && g.getOpening() == Opening::Swap;
        const int x = PANEL_X;
        int y = ORIGIN - SPACING;

        DrawText("GOMOKU", x, y, 40, T().ink);
        y += 48;
        if (g.getMode() == Mode::VsAI)
            DrawText(TextFormat("vs AI (%s)  -  you play %s", difficultyName(g.getDifficulty()),
                                colorName(g.getHuman())), x, y, 16, T().quiet);
        else if (swapHotseat)
            DrawText(TextFormat("Two players  -  P1 %s, P2 %s", colorName(g.isSwapped() ? Player::White : Player::Black),
                                colorName(g.isSwapped() ? Player::Black : Player::White)), x, y, 16, T().quiet);
        else
            DrawText("Two players (hotseat)", x, y, 16, T().quiet);
        y += 20;
        DrawText(TextFormat("Opening: %s", openingName(g.getOpening())), x, y, 16, T().quiet);
        y += 28;

        if (g.getScreen() == Screen::GameOver)
            DrawText("Game over", x, y, 26, T().accent);
        else if (g.isFindingHint())
            DrawText("Finding a hint...", x, y, 26, T().hint);
        else if (g.isThinking() && g.getMode() == Mode::VsAI)
            DrawText("AI is thinking...", x, y, 26, T().ink);
        else
        {
            DrawText("Turn:", x, y, 26, T().ink);
            drawStone({float(x + 110), float(y + 13)}, b.getToMove(), 1.0f);
            DrawText(colorName(b.getToMove()), x + 135, y, 26, T().ink);
            if (swapHotseat && g.getMoveCount() >= 3)
                DrawText(TextFormat("(%s)", playerOf(g, b.getToMove())), x + 220, y, 26, T().quiet);
        }
        y += 40;

        DrawText(TextFormat("Moves: %d", g.getMoveCount()), x, y, 20, T().ink);
        if (g.getLastMove() >= 0)
            DrawText(TextFormat("Last: %s", cellName(g.getLastMove()).c_str()), x + 140, y, 20, T().ink);
        y += 30;

        DrawText("Captured stones", x, y, 18, T().quiet);
        y += 22;
        DrawText(TextFormat("Black %d / 10    White %d / 10",
                            b.getCaptures(Player::Black), b.getCaptures(Player::White)), x, y, 20, T().ink);
        y += 32;

        // The AI timer required by the subject.
        DrawText("AI thinking time", x, y, 18, T().quiet);
        y += 22;
        if (g.isThinking())
            DrawText(TextFormat("%.1f ms ...", g.getThinkingMs()), x, y, 34, T().quiet);
        else if (!g.hasSearched())
            DrawText("-- ms", x, y, 34, T().ink);
        else
        {
            const double ms = g.getLastSearch().ms;
            DrawText(TextFormat("%.1f ms", ms), x, y, 34, ms > 500.0 ? T().accent : T().ink);
        }
        y += 38;
        if (g.hasSearched())
            DrawText(TextFormat("average %.1f ms", g.getAverageAiMs()), x, y, 18, T().quiet);
        y += 30;

        drawDebugPanel(g, y);

        const bool over = g.getScreen() == Screen::GameOver;
        if (over)
            drawGameOverBanner(g, 470);
        else
            drawAlerts(g, 470);

        if (!over)
        {
            // The hint button shows how many hints the player to move has left.
            const int left = g.hintsLeft();
            const char* label = g.getSuggestion() >= 0 ? "Hide hint"
                              : left < 0              ? "Hint (S)"
                              : left == 0             ? "No hints"
                                                      : TextFormat("Hints: %d", left);
            button(panelButton(0), label, g.humanCanPlay() && (left != 0 || g.getSuggestion() >= 0));
        }
        button(panelButton(1), "Undo (U)", g.getMoveCount() > 0);
        button(panelButton(2), over ? "Again (R)" : "Restart (R)");
        button(panelButton(3), "Menu (Esc)");

        DrawText(TextFormat("T theme: %s  -  M sound: %s", T().name, Audio::isEnabled() ? "on" : "off"),
                 x, WIN_H - 42, 16, T().quiet);
        DrawText("F full screen", x, WIN_H - 22, 16, T().quiet);
    }

    void drawMenu(const Game& g)
    {
        const float cx = WIN_W / 2.0f;
        textCentered("GOMOKU", cx, 90, 80, T().ink);
        if (T().hearts)
        {
            drawHeart({cx - 230, 130}, 22, T().accent);
            drawHeart({cx + 230, 130}, 22, T().accent);
        }
        textCentered("19x19  -  five in a row or ten captures", cx, 185, 22, T().quiet);

        // Same order as Game::handleMenu().
        button(menuButton(0), "Player vs AI");
        button(menuButton(1), "Two players (hotseat)");
        button(menuButton(2), g.getHumanChoice() == Player::Black ? "You play: Black (first)" : "You play: White (second)");
        button(menuButton(3), TextFormat("AI: %s (%s)", difficultyName(g.getDifficulty()), difficultyDepth(g.getDifficulty())));
        button(menuButton(4), TextFormat("Opening: %s", openingName(g.getOpening())));
        button(menuButton(5), g.getHintLimit() < 0 ? "Hints: unlimited"
                                                   : TextFormat("Hints: %d per player", g.getHintLimit()));
        button(menuButton(6), TextFormat("Theme: %s (T)", T().name));
        button(menuButton(7), Audio::isEnabled() ? "Sound: on (M)" : "Sound: off (M)");
        button(menuButton(8), "Quit (Esc)");

        textCentered(openingRule(g.getOpening()), cx, 732, 18, T().hint);
        textCentered("U undo  -  R restart  -  S hint  -  D AI reasoning  -  F full screen  -  Esc menu",
                     cx, 758, 18, T().quiet);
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
    ClearBackground(T().bg);
    if (g.getScreen() == Screen::Menu)
    {
        drawMenu(g);
        return;
    }
    drawBoard(g);
    drawPanel(g);
}
