#include "deck_focus.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static time_t local_date(int year, int month, int day, int hour, int minute)
{
    struct tm t = {0};
    t.tm_year = year - 1900;
    t.tm_mon = month - 1;
    t.tm_mday = day;
    t.tm_hour = hour;
    t.tm_min = minute;
    t.tm_isdst = -1;
    return mktime(&t);
}

int main(void)
{
    deck_focus_attr_t f;
    deck_act_arg_t arg = {0};
    time_t monday = local_date(2026, 11, 9, 9, 0);
    deck_focus_defaults(&f);
    assert(f.settings.work_min == 25);
    assert(f.settings.daily_goal_min == 150);
    assert(f.settings.auto_start_breaks);
    assert(f.timer.phase == DECK_FOCUS_WORK);
    assert(f.timer.remain_s == 1500);
    arg.u8 = 15;
    assert(deck_focus_apply(&f, DECK_ACT_FOCUS_SET_DURATION, &arg));
    assert(f.timer.remain_s == 900);
    f.timer.run = true;
    f.timer.remain_s = 1;
    assert(deck_focus_tick(&f, monday, true) == DECK_FOCUS_COMPLETE_WORK);
    assert(f.timer.phase == DECK_FOCUS_SHORT_BREAK);
    assert(f.timer.run);
    assert(f.history.days[0].minutes == 15);
    assert(f.history.days[0].sessions == 1);
    assert(deck_focus_tick(&f, monday, true) == DECK_FOCUS_COMPLETE_NONE);
    f.timer.remain_s = 1;
    assert(deck_focus_tick(&f, monday, true) == DECK_FOCUS_COMPLETE_SHORT_BREAK);
    assert(f.timer.phase == DECK_FOCUS_WORK && !f.timer.run);
    f.history.cycle_position = 3;
    f.timer.remain_s = 1;
    f.timer.run = true;
    assert(deck_focus_tick(&f, monday, true) == DECK_FOCUS_COMPLETE_WORK);
    assert(f.timer.phase == DECK_FOCUS_LONG_BREAK);
    assert(f.history.cycle_position == 0);
    deck_focus_reset_runtime(&f);
    assert(f.timer.phase == DECK_FOCUS_WORK && !f.timer.run);
    assert(f.history.days[0].sessions == 2);
    {
        deck_act_arg_t off = { .b = false };
        assert(deck_focus_apply(&f, DECK_ACT_FOCUS_SET_AUTO_BREAK, &off));
        f.timer.remain_s = 1;
        f.timer.run = true;
        assert(deck_focus_tick(&f, monday, false) == DECK_FOCUS_COMPLETE_WORK);
        assert(f.timer.phase == DECK_FOCUS_SHORT_BREAK && !f.timer.run);
        assert(f.history.days[0].sessions == 2);
        assert(deck_focus_prune(&f, local_date(2026, 11, 16, 8, 0), true));
        assert(f.history.days[0].minutes == 0);
        assert(f.history.cycle_position == 1);
    }
    f.history.week_key = 20261109;
    f.history.days[0].date_key = 20261109;
    f.history.days[0].minutes = 45;
    f.history.days[0].sessions = 3;
    f.history.days[0].best_minutes = 15;
    f.history.days[0].best_hhmm = 1000;
    f.history.recent_count = 0;
    memset(f.history.days + 1, 0, sizeof(f.history.days) - sizeof(f.history.days[0]));
    memset(f.history.recent, 0, sizeof(f.history.recent));
    assert(deck_focus_history_valid(&f.history));
    assert(!deck_focus_prune(&f, local_date(2020, 1, 6, 8, 0), true));
    assert(f.history.week_key == 20261109);
    assert(f.history.days[0].minutes == 45);
    deck_focus_reset_runtime(&f);
    f.timer.run = true;
    f.timer.remain_s = 1;
    assert(deck_focus_tick(&f, monday, true) == DECK_FOCUS_COMPLETE_WORK);
    assert(f.history.week_key == 20261109);
    assert(f.history.days[0].minutes == 60);
    f.history.days[0].best_hhmm = 1061;
    assert(!deck_focus_history_valid(&f.history));
    {
        time_t friday = local_date(2026, 11, 20, 10, 0);
        deck_focus_defaults(&f);
        arg.u8 = 15;
        assert(deck_focus_apply(&f, DECK_ACT_FOCUS_SET_DURATION, &arg));
        f.timer.run = true;
        f.timer.remain_s = 1;
        assert(deck_focus_tick(&f, friday, true) == DECK_FOCUS_COMPLETE_WORK);
        assert(f.history.week_key == 20261116);
        assert(f.history.days[4].date_key == 20261120);
        assert(f.history.days[4].minutes == 15);
        assert(f.history.days[4].sessions == 1);
    }
    {
        time_t friday = local_date(2026, 11, 20, 10, 0);
        deck_focus_defaults(&f);
        arg.u8 = 15;
        assert(deck_focus_apply(&f, DECK_ACT_FOCUS_SET_DURATION, &arg));
        f.history.week_key = 20261123;
        f.timer.run = true;
        f.timer.remain_s = 1;
        assert(deck_focus_tick(&f, friday, true) == DECK_FOCUS_COMPLETE_WORK);
        assert(f.history.week_key == 20261116);
        assert(f.history.days[4].date_key == 20261120);
        assert(f.history.days[4].minutes == 15);
        assert(f.history.days[4].sessions == 1);
        assert(deck_focus_history_valid(&f.history));
    }
    {
        deck_focus_defaults(&f);
        f.history.week_key = 20261116;
        f.history.days[0].date_key = 20261116;
        f.history.days[0].minutes = 45;
        f.history.days[0].sessions = 1;
        f.history.days[0].best_minutes = 45;
        f.history.days[0].best_hhmm = 1000;
        assert(deck_focus_history_valid(&f.history));
        assert(!deck_focus_prune(&f, local_date(2040, 1, 2, 8, 0), true));
        assert(f.history.week_key == 20261116);
        assert(f.history.days[0].minutes == 45);
        assert(deck_focus_prune(&f, local_date(2026, 11, 23, 8, 0), true));
        assert(f.history.week_key == 20261123);
        assert(f.history.days[0].minutes == 0);
    }
    printf("Focus backend tests passed\n");
    return 0;
}
