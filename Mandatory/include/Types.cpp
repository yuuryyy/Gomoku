#include "Types.hpp"

Player opponent(Player p)
{
    return p == Player::Black ? Player::White : p == Player::White ? Player::Black : Player::None;
}

//convert x,y coordinates to cell index
int toIdx(int x, int y)
{
    return y * N + x;
}

//convert cell index to x coordinate
int idxX(int idx)
{
    return idx % N;
}

//convert cell index to y coordinate
int idxY(int idx)
{
    return idx / N;
}
