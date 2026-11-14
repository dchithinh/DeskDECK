#include "deck_focus.h"

#include <string.h>

static bool local_parts(time_t now, struct tm *out)
{
#ifdef _WIN32
    struct tm *p = localtime(&now);
    if (p == NULL) return false;
    *out = *p;
    return true;
#else
    return localtime_r(&now, out) != NULL;
#endif
}

static uint32_t date_key(const struct tm *t)
{
    return (uint32_t)(t->tm_year + 1900) * 10000u +
           (uint32_t)(t->tm_mon + 1) * 100u + (uint32_t)t->tm_mday;
}

uint32_t deck_focus_date_key(time_t now)
{
    struct tm t;
    return local_parts(now, &t) ? date_key(&t) : 0;
}

uint32_t deck_focus_week_key(time_t now)
{
    struct tm t;
    if (!local_parts(now, &t)) return 0;
    t.tm_mday -= (t.tm_wday + 6) % 7;
    t.tm_hour = 12;
    t.tm_min = 0;
    t.tm_sec = 0;
    t.tm_isdst = -1;
    if (mktime(&t) == (time_t)-1) return 0;
    return date_key(&t);
}

void deck_focus_reset_runtime(deck_focus_attr_t *f)
{
    if (f == NULL) return;
    f->timer.phase = DECK_FOCUS_WORK;
    f->timer.len_s = (uint16_t)f->settings.work_min * 60;
    f->timer.remain_s = f->timer.len_s;
    f->timer.run = false;
}

void deck_focus_defaults(deck_focus_attr_t *f)
{
    if (f == NULL) return;
    memset(f, 0, sizeof(*f));
    f->settings.work_min = 25;
    f->settings.daily_goal_min = 150;
    f->settings.auto_start_breaks = true;
    deck_focus_reset_runtime(f);
}

bool deck_focus_apply(deck_focus_attr_t *f, deck_act_t act, const deck_act_arg_t *arg)
{
    if (f == NULL) return false;
    switch (act) {
    case DECK_ACT_FOCUS_SET_DURATION:
    case DECK_ACT_SET_MINUTES:
        if (arg == NULL || (arg->u8 != 15 && arg->u8 != 25 && arg->u8 != 45)) return false;
        f->settings.work_min = arg->u8;
        deck_focus_reset_runtime(f);
        return true;
    case DECK_ACT_FOCUS_SET_DAILY_GOAL:
        if (arg == NULL || arg->u16 < 30 || arg->u16 > 480 || arg->u16 % 30) return false;
        f->settings.daily_goal_min = arg->u16;
        return true;
    case DECK_ACT_FOCUS_SET_AUTO_BREAK:
        if (arg == NULL) return false;
        f->settings.auto_start_breaks = arg->b;
        return true;
    case DECK_ACT_TOGGLE_RUN:
        if (f->timer.remain_s == 0) f->timer.remain_s = f->timer.len_s;
        f->timer.run = !f->timer.run;
        return true;
    case DECK_ACT_PAUSE:
        if (!f->timer.run) return false;
        f->timer.run = false;
        return true;
    case DECK_ACT_RESET:
        f->timer.remain_s = f->timer.len_s;
        f->timer.run = false;
        return true;
    case DECK_ACT_SKIP_S:
        if (arg == NULL) return false;
        if (f->timer.remain_s <= arg->u16) {
            f->timer.remain_s = 0;
            f->timer.run = false;
        } else f->timer.remain_s -= arg->u16;
        return true;
    default:
        return false;
    }
}

bool deck_focus_prune(deck_focus_attr_t *f, time_t now, bool valid_date)
{
    uint32_t week;
    uint8_t cycle;
    if (f == NULL || !valid_date) return false;
    week = deck_focus_week_key(now);
    if (week < 20200101u || (f->history.week_key != 0 && week <= f->history.week_key)) return false;
    cycle = f->history.cycle_position;
    memset(&f->history, 0, sizeof(f->history));
    f->history.week_key = week;
    f->history.cycle_position = cycle;
    return true;
}

static void record_work(deck_focus_attr_t *f, time_t now, bool valid_date)
{
    struct tm t;
    uint32_t week;
    deck_focus_day_t *d;
    uint16_t hhmm;
    uint8_t i;
    if (!valid_date || !local_parts(now, &t)) return;
    week = deck_focus_week_key(now);
    if (week < 20200101u || week != f->history.week_key) return;
    i = (uint8_t)((t.tm_wday + 6) % 7);
    d = &f->history.days[i];
    hhmm = (uint16_t)(t.tm_hour * 100 + t.tm_min);
    d->date_key = date_key(&t);
    d->minutes += f->settings.work_min;
    d->sessions++;
    if (f->settings.work_min > d->best_minutes) {
        d->best_minutes = f->settings.work_min;
        d->best_hhmm = hhmm;
    }
    if (f->history.recent_count < DECK_FOCUS_RECENTS) f->history.recent_count++;
    for (i = f->history.recent_count - 1; i > 0; --i) f->history.recent[i] = f->history.recent[i - 1];
    f->history.recent[0].date_key = date_key(&t);
    f->history.recent[0].hhmm = hhmm;
    f->history.recent[0].minutes = f->settings.work_min;
}

deck_focus_complete_t deck_focus_tick(deck_focus_attr_t *f, time_t now, bool valid_date)
{
    deck_focus_complete_t complete;
    if (f == NULL || !f->timer.run || f->timer.remain_s == 0) return DECK_FOCUS_COMPLETE_NONE;
    f->timer.remain_s--;
    if (f->timer.remain_s != 0) return DECK_FOCUS_COMPLETE_NONE;
    complete = f->timer.phase == DECK_FOCUS_WORK ? DECK_FOCUS_COMPLETE_WORK :
               f->timer.phase == DECK_FOCUS_SHORT_BREAK ? DECK_FOCUS_COMPLETE_SHORT_BREAK :
               DECK_FOCUS_COMPLETE_LONG_BREAK;
    if (complete == DECK_FOCUS_COMPLETE_WORK) {
        (void)deck_focus_prune(f, now, valid_date);
        record_work(f, now, valid_date);
        f->history.cycle_position = (uint8_t)((f->history.cycle_position + 1) % 4);
        f->timer.phase = f->history.cycle_position == 0 ? DECK_FOCUS_LONG_BREAK : DECK_FOCUS_SHORT_BREAK;
        f->timer.len_s = f->timer.phase == DECK_FOCUS_LONG_BREAK ? 900 : 300;
        f->timer.remain_s = f->timer.len_s;
        f->timer.run = f->settings.auto_start_breaks;
    } else {
        deck_focus_reset_runtime(f);
    }
    return complete;
}
