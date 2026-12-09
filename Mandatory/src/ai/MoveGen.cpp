#include "ai/MoveGen.hpp"
#include "core/Board.hpp"

namespace
{
    // Value of a live window of 5 cells once the candidate stone is added
    // (index = stones of one color in the window AFTER the move).
    // Index 5 means the move completes a five.
    const int GAIN[6] = {0, 1, 10, 100, 1'000, 100'000};

    constexpr int FIVE_THRESHOLD = 100'000;   // a gain >= this makes a five
    constexpr int CAPTURE_BONUS  = 3'000;     // taking a pair
    constexpr int SAVE_BONUS     = 2'000;     // playing where the opponent would capture
    constexpr int WIN_BONUS      = 4 * FIVE_THRESHOLD;
    constexpr int BLOCK_BONUS    = 2 * FIVE_THRESHOLD;

    // How much each color gains by putting a stone on idx: for each of the 4
    // axes we read the 9 cells centered on idx and look at the 5 windows of
    // five that contain idx. A window holding no stone of the other color is
    // "live" and is worth GAIN[stones of that color in it, new one included].
    // gain[1] = Black's gain, gain[2] = White's gain.
    void lineGains(const Board& b, int idx, int gain[3])
    {
        const int x = idxX(idx), y = idxY(idx);
        gain[1] = gain[2] = 0;

        for (int d = 0; d < 4; d++)
        {
            int cell[9];   // offsets -4..+4: 0 empty, 1 Black, 2 White, 3 off-board
            for (int k = 0; k < 9; k++)
            {
                const int nx = x + (k - 4) * DX[d], ny = y + (k - 4) * DY[d];
                cell[k] = inside(nx, ny) ? int(b.getAt(toIdx(nx, ny))) : 3;
            }
            // Slide a 5-cell window over the 9 cells: count[c] = cells of kind c.
            int count[4] = {0, 0, 0, 0};
            for (int k = 0; k < 5; k++)
                count[cell[k]]++;
            for (int start = 0; ; start++)
            {
                if (count[3] == 0)                      // window fully on the board
                {
                    if (count[2] == 0)
                        gain[1] += GAIN[count[1] + 1];  // +1: the stone placed on idx
                    if (count[1] == 0)
                        gain[2] += GAIN[count[2] + 1];
                }
                if (start == 4)
                    break;
                count[cell[start]]--;
                count[cell[start + 5]]++;
            }
        }
    }

    // Empty cells at distance 1 or 2 from a stone along the 8 lines.
    int collectCandidates(const Board& b, int* cells)
    {
        bool seen[CELLS] = {};
        int count = 0;
        for (int i = 0; i < CELLS; i++)
        {
            if (b.getAt(i) == Player::None)
                continue;
            const int x = idxX(i), y = idxY(i);
            for (int d = 0; d < 8; d++)
                for (int dist = 1; dist <= 2; dist++)
                {
                    const int nx = x + dist * DX[d], ny = y + dist * DY[d];
                    if (!inside(nx, ny))
                        break;
                    const int n = toIdx(nx, ny);
                    if (!seen[n] && b.getAt(n) == Player::None)
                    {
                        seen[n] = true;
                        cells[count++] = n;
                    }
                }
        }
        return count;
    }
}

int generateMoves(const Board& b, ScoredMove* out)
{
    const Player me = b.getToMove(), opp = opponent(me);

    int cells[CELLS];
    const int cellCount = collectCandidates(b, cells);

    // Empty board: start in the center.
    if (cellCount == 0)
    {
        const int center = toIdx(N / 2, N / 2);
        if (b.getAt(center) != Player::None)
            return 0;
        out[0] = {Move{int16_t(center)}, 0};
        return 1;
    }

    bool capturesHere[CELLS];
    bool anyWin = false, anyBlock = false;
    for (int c = 0; c < cellCount; c++)
    {
        const int idx = cells[c];
        int gain[3];
        lineGains(b, idx, gain);
        const int attack  = gain[int(me)];           // what I build here
        const int defense = gain[int(opp)];          // what I take away from the opponent
        int score = attack + defense * 9 / 10;

        capturesHere[c] = b.wouldCapture(idx, me);
        if (capturesHere[c])
            score += CAPTURE_BONUS;
        if (b.wouldCapture(idx, opp))
            score += SAVE_BONUS;

        // Forced moves get a huge bonus so they always come first.
        if (attack >= FIVE_THRESHOLD)
        {
            score += WIN_BONUS;
            anyWin = true;
        }
        else if (defense >= FIVE_THRESHOLD)
        {
            score += BLOCK_BONUS;
            anyBlock = true;
        }
        out[c] = {Move{int16_t(idx)}, score};
    }

    // Forced situations: drop every move that does not matter.
    //   - opponent already has a five (it could not win yet only because it
    //     can be broken) -> only captures: any other move loses at once.
    //   - I can make five     -> only the five-making moves.
    //   - opponent has a four -> only blocks, and captures (they may break it).
    const bool mustBreak = b.hasFive(opp);
    if (!mustBreak && !anyWin && !anyBlock)
        return cellCount;
    // A forced move can be a forbidden double-three: only legal ones are kept,
    // and if none is legal we fall back to the full list.
    int kept = 0;
    for (int c = 0; c < cellCount; c++)
    {
        bool forced;
        if (mustBreak)
            forced = capturesHere[c];
        else if (anyWin)
            forced = out[c].score >= WIN_BONUS;
        else
            forced = out[c].score >= BLOCK_BONUS || capturesHere[c];
        if (forced && b.isLegal(out[c].move))
            out[kept++] = out[c];
    }
    return kept > 0 ? kept : cellCount;
}
