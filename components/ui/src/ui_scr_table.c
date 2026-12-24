#include "ui_scr.h"

#include <stddef.h>
#include <string.h>

void scr_home_reg(void);
void scr_focus_reg(void);
void scr_room_reg(void);
void scr_music_reg(void);
void scr_settings_reg(void);
void scr_camera_reg(void);
void scr_weather_reg(void);
void scr_crew_reg(void);

static ui_scr_ops_t s_ops[STATE_COUNT];

void ui_scr_reg(const ui_scr_ops_t *ops)
{
    if (ops == NULL || ops->state >= STATE_COUNT) {
        return;
    }
    s_ops[ops->state] = *ops;
}

void ui_scr_reg_all(void)
{
    memset(s_ops, 0, sizeof(s_ops));
    scr_home_reg();
    scr_focus_reg();
    scr_room_reg();
    scr_music_reg();
    scr_settings_reg();
    scr_camera_reg();
    scr_weather_reg();
    scr_crew_reg();
}

const ui_scr_ops_t *ui_scr_ops(sm_state_t state)
{
    if (state >= STATE_COUNT || s_ops[state].on_entry == NULL) {
        return NULL;
    }
    return &s_ops[state];
}
