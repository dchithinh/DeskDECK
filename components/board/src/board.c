#include "board/board.h"
#include "board_priv.h"

bool board_init(void)
{
    board_i2c_recover();
    return true;
}
