#include "ai/Evaluator.hpp"
#include "core/Board.hpp"
#include <vector>

// ============================================================================
// How the heuristic works
//
// 1. Windows of five.
//    A player can only ever win on a segment of 5 consecutive cells (a
//    "window") that contains none of the opponent's stones. The board has
//    1020 such windows (rows, columns and both diagonals). We walk along every
//    line of the board and slide a 5-cell window over it, counting the stones
//    of each color (each cell is read once per direction, which is fast):
//      - only my stones in it  -> it is still a possible five for me, worth
//                                 WINDOW_SCORE[number of my stones]
//      - only enemy stones     -> same for the opponent
//      - both colors           -> dead, worth 0 for both.
//    This automatically rewards the right shapes: an open three  _XXX_  lies
//    in 3 live windows while a blocked three  OXXX_  lies in only 1; split
//    shapes like  X_XX  are counted too. No pattern table is needed.
//
// 2. Threats and tempo.
//    A window with 4 of my stones and 1 empty cell is a "four": one move from
//    five. If it is my turn and I have a four, I win next move. If it is the
//    opponent's turn and I have fours on two different cells, he can only
//    block one. These cases get FORCED_WIN. The side to move also gets a 25%
//    bonus because it is the one that can act on its threats first.
//
// 3. Captures.
//    Each captured pair is worth more and more as a player gets close to the
//    10 stones that win. A pair that can be captured right now (X O O _ )
//    is counted as a threat.
// ============================================================================
namespace
{
    // Value of a live window holding 0..5 stones of one color.
    const int WINDOW_SCORE[6]  = {0, 1, 12, 150, 2'500, 10'000};

    // Value of having captured 0..4 pairs (5 pairs = win, handled by Board).
    const int CAPTURE_SCORE[5] = {0, 400, 1'000, 2'500, 7'000};
    const int CAPTURE_THREAT   = 300;

    // A full line of the board (row, column or diagonal) of length >= 5.
    struct Line
    {
        int16_t cells[N];
        int     length = 0;
    };

    // The 96 lines of the board, computed once.
    const std::vector<Line>& allLines()
    {
        static const std::vector<Line> lines = []
        {
            std::vector<Line> list;
            for (int y = 0; y < N; y++)
                for (int x = 0; x < N; x++)
                    for (int d = 0; d < 4; d++)
                    {
                        // Only start a line on its first cell (previous cell off-board).
                        if (inside(x - DX[d], y - DY[d]))
                            continue;
                        Line line;
                        for (int cx = x, cy = y; inside(cx, cy); cx += DX[d], cy += DY[d])
                            line.cells[line.length++] = int16_t(toIdx(cx, cy));
                        if (line.length >= WIN_LENGTH)
                            list.push_back(line);
                    }
            return list;
        }();
        return lines;
    }

    // Remembers up to two DIFFERENT cells that would complete a five.
    struct FourCells
    {
        int cells[2] = {-1, -1};
        int count = 0;

        void add(int idx)
        {
            if (count == 2 || (count == 1 && cells[0] == idx))
                return;
            cells[count++] = idx;
        }
    };

    // Everything measured for one color (index 1 = Black, 2 = White).
    struct Tally
    {
        long      windows = 0;          // sum of WINDOW_SCORE over live windows
        FourCells fours;                // cells completing a five
        int       captureThreats = 0;   // pairs capturable right now
    };

    // Scans one line and adds its windows and capture threats to tally[].
    void scanLine(const Board& b, const Line& line, Tally tally[3])
    {
        int v[N];                                   // 0 empty, 1 Black, 2 White
        for (int k = 0; k < line.length; k++)
            v[k] = int(b.getAt(line.cells[k]));

        // Sliding window of 5: count[c] = stones of color c in v[start..start+4].
        int count[3] = {0, 0, 0};
        for (int k = 0; k < WIN_LENGTH; k++)
            count[v[k]]++;
        for (int start = 0; ; start++)
        {
            for (int p = 1; p <= 2; p++)
            {
                if (count[3 - p] != 0)
                    continue;                       // the other color blocks this window
                tally[p].windows += WINDOW_SCORE[count[p]];
                if (count[p] == WIN_LENGTH - 1)
                    for (int k = start; k < start + WIN_LENGTH; k++)
                        if (v[k] == 0)
                            tally[p].fours.add(line.cells[k]);
            }
            if (start + WIN_LENGTH >= line.length)
                break;
            count[v[start]]--;
            count[v[start + WIN_LENGTH]]++;
        }

        // Capture threats:  p O O _  or  _ O O p  (O = other color).
        for (int k = 0; k + 3 < line.length; k++)
        {
            if (v[k + 1] == 0 || v[k + 1] != v[k + 2])
                continue;
            const int pair = v[k + 1], p = 3 - pair;
            if ((v[k] == p && v[k + 3] == 0) || (v[k] == 0 && v[k + 3] == p))
                tally[p].captureThreats++;
        }
    }

    long captureScore(const Board& b, Player p, int threats)
    {
        int pairs = b.getCaptures(p) / 2;
        if (pairs > 4)
            pairs = 4;
        // Threats become more dangerous the closer p is to 5 pairs.
        return CAPTURE_SCORE[pairs] + long(threats) * CAPTURE_THREAT * (1 + pairs);
    }
}

int Evaluator::evaluate(const Board& b, Player me)
{
    const Player opp = opponent(me);

    // ---- 1. windows and capture threats, for both colors ---------------------
    Tally tally[3];
    for (const Line& line : allLines())
        scanLine(b, line, tally);
    const Tally& mine = tally[int(me)];
    const Tally& theirs = tally[int(opp)];

    // ---- 2. forced situations ------------------------------------------------
    const bool myTurn = b.getToMove() == me;
    if (myTurn && mine.fours.count > 0)
        return FORCED_WIN;                 // I complete five now
    if (!myTurn && theirs.fours.count > 0)
        return -FORCED_WIN;                // they complete five now
    if (myTurn && theirs.fours.count >= 2)
        return -FORCED_WIN + 1;            // I can only block one of them
    if (!myTurn && mine.fours.count >= 2)
        return FORCED_WIN - 1;             // they can only block one of them

    // ---- 3. captures ---------------------------------------------------------
    long myScore    = mine.windows   + captureScore(b, me,  mine.captureThreats);
    long theirScore = theirs.windows + captureScore(b, opp, theirs.captureThreats);

    // ---- tempo: the side to move acts first ----------------------------------
    if (myTurn)
        myScore = myScore * 5 / 4;
    else
        theirScore = theirScore * 5 / 4;

    long score = myScore - theirScore;
    if (score > FORCED_WIN - 2)
        score = FORCED_WIN - 2;
    if (score < -FORCED_WIN + 2)
        score = -FORCED_WIN + 2;
    return int(score);
}
