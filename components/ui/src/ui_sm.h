#ifndef UI_SM_H
#define UI_SM_H

#include <stdint.h>

typedef enum {
    STATE_HOME = 0,
    STATE_FOCUS,
    STATE_FOCUS_SETTINGS,
    STATE_ROOM,
    STATE_MUSIC,
    STATE_SETTINGS,
    STATE_WIFI,
    STATE_SLEEP,
    STATE_SLEEP_TIMEOUT,
    STATE_INFO,
    STATE_ADD,
    STATE_CAMERA,
    STATE_CAMERA_SETUP,
    STATE_COUNT,
    STATE_NONE = 0xFF
} sm_state_t;

typedef enum {
    EVENT_BOOT = 0,
    EVENT_OPEN_HOME,
    EVENT_OPEN_FOCUS,
    EVENT_OPEN_FOCUS_SETTINGS,
    EVENT_OPEN_ROOM,
    EVENT_OPEN_MUSIC,
    EVENT_OPEN_SETTINGS,
    EVENT_OPEN_WIFI,
    EVENT_OPEN_SLEEP,
    EVENT_OPEN_SLEEP_TIMEOUT,
    EVENT_OPEN_INFO,
    EVENT_OPEN_ADD,
    EVENT_OPEN_CAMERA,
    EVENT_OPEN_CAMERA_SETUP,
    EVENT_TICK,
    EVENT_NONE
} sm_event_t;

void ui_sm_init(void);
void ui_sm_post(sm_event_t event);
sm_state_t ui_sm_state(void);

#endif
