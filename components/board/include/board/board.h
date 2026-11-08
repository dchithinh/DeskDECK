#ifndef BOARD_BOARD_H
#define BOARD_BOARD_H

#include "board/pins.h"

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

bool board_init(void);
bool board_display_start(void);
bool board_display_started(void);
bool board_display_lock(uint32_t timeout_ms);
void board_display_unlock(void);
void board_backlight_set(uint8_t pct);
bool board_rtc_init(void);
bool board_rtc_get(time_t *out);
bool board_rtc_set(time_t now);

#ifdef __cplusplus
}
#endif

#endif
