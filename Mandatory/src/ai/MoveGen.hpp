#pragma once

#include "Types.hpp"

class Board;

// Planned move-generation interface; writes up to max candidate moves into out.
int generateMoves(const Board& b, Move* out, int max);
