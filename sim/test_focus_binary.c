#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"

#include <assert.h>
#include <stdio.h>
#include <windows.h>

int main(void)
{
    deck_id_t id;
    deck_obj_t obj;
    deck_act_arg_t arg = {0};
    (void)remove("deskdeck_sim.cfg");
    (void)remove("focus.bin");
    board_init();
    board_display_start();
    hw_init();
    deck_init();
    id = deck_create(DECK_TYPE_FOCUS, "Focus");
    assert(id != DECK_ID_NONE);
    assert(!deck_action(id, DECK_ACT_FOCUS_SET_AUTO_BREAK, NULL));
    arg.u8 = 45;
    assert(deck_action(id, DECK_ACT_FOCUS_SET_DURATION, &arg));
    arg.u16 = 210;
    assert(deck_action(id, DECK_ACT_FOCUS_SET_DAILY_GOAL, &arg));
    arg.b = false;
    assert(deck_action(id, DECK_ACT_FOCUS_SET_AUTO_BREAK, &arg));
    assert(deck_get_obj(id, &obj));
    obj.attr.focus.history.week_key = 20261109;
    obj.attr.focus.history.days[0].date_key = 20261109;
    obj.attr.focus.history.days[0].minutes = 45;
    obj.attr.focus.history.days[0].sessions = 1;
    obj.attr.focus.history.days[0].best_minutes = 45;
    obj.attr.focus.history.days[0].best_hhmm = 1000;
    obj.attr.focus.history.cycle_position = 2;
    assert(deck_ingest(id, &obj));
    {
        FILE *saved = NULL;
        for (int wait = 0; wait < 40 && saved == NULL; wait++) {
            Sleep(100);
            saved = fopen("focus.bin", "rb");
        }
        assert(saved != NULL);
        fclose(saved);
    }
    deck_init();
    id = deck_find(DECK_TYPE_FOCUS);
    assert(id != DECK_ID_NONE && deck_get_obj(id, &obj));
    assert(obj.attr.focus.settings.work_min == 45);
    assert(obj.attr.focus.settings.daily_goal_min == 210);
    assert(!obj.attr.focus.settings.auto_start_breaks);
    assert(obj.attr.focus.history.days[0].minutes == 45);
    assert(obj.attr.focus.history.cycle_position == 2);
    assert(obj.attr.focus.timer.phase == DECK_FOCUS_WORK);
    assert(!obj.attr.focus.timer.run && obj.attr.focus.timer.remain_s == 2700);
    obj.attr.focus.history.days[0].best_hhmm = 1061;
    assert(deck_ingest(id, &obj));
    arg.u16 = 240;
    assert(deck_action(id, DECK_ACT_FOCUS_SET_DAILY_GOAL, &arg));
    Sleep(2200);
    deck_init();
    id = deck_find(DECK_TYPE_FOCUS);
    assert(id != DECK_ID_NONE && deck_get_obj(id, &obj));
    assert(obj.attr.focus.settings.daily_goal_min == 240);
    assert(obj.attr.focus.history.week_key == 0);
    printf("Binary Focus persistence passed\n");
    return 0;
}
