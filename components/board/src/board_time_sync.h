#ifndef BOARD_TIME_SYNC_H
#define BOARD_TIME_SYNC_H

#include <stdbool.h>

bool board_time_sync_start(void);
void board_time_sync_disconnected(void);

#endif
