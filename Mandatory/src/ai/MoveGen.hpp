#pragma once

#include "Types.hpp"

class Board;

int generateMoves(const Board& b, Move* out, int max);
