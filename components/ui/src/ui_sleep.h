#ifndef UI_SLEEP_H
#define UI_SLEEP_H

#include <stdbool.h>
#include <stdint.h>

void ui_sleep_init(void);
void ui_sleep_tick(void);
void ui_sleep_set_wake_lock(uint32_t reason, bool held);

#endif
