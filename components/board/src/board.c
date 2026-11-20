#include "board/board.h"
#include "board_priv.h"

#include "esp_system.h"

bool board_init(void)
{
    board_i2c_recover();
    return true;
}

void board_restart(void)
{
    esp_restart();
}
