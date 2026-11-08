#ifndef BOARD_PRIV_H
#define BOARD_PRIV_H

#include "driver/i2c_master.h"

void board_i2c_recover(void);
i2c_master_bus_handle_t board_i2c_bus(void);

#endif
