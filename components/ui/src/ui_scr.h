#ifndef UI_SCR_H
#define UI_SCR_H

#include "lvgl.h"
#include "ui_sm.h"

typedef struct {
    sm_state_t state;
    void (*on_entry)(lv_obj_t *root);
    void (*on_do)(void);
    void (*on_exit)(void);
} ui_scr_ops_t;

void ui_scr_reg(const ui_scr_ops_t *ops);
void ui_scr_reg_all(void);
const ui_scr_ops_t *ui_scr_ops(sm_state_t state);

#endif
