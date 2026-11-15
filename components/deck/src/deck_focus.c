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

static bool parse_date_key(uint32_t key, struct tm *out)
{
    int year = (int)(key / 10000u);
    int month = (int)((key / 100u) % 100u);
    int day = (int)(key % 100u);
    time_t epoch;
    if (year < 2020 || year > 2099 || month < 1 || month > 12 || day < 1 || day > 31)
        return false;
    memset(out, 0, sizeof(*out));
    out->tm_year = year - 1900;
    out->tm_mon = month - 1;
    out->tm_mday = day;
    out->tm_hour = 12;
    out->tm_isdst = -1;
    epoch = mktime(out);
    return epoch != (time_t)-1 && date_key(out) == key;
}

static bool hhmm_valid(uint16_t hhmm)
{
    return hhmm / 100 < 24 && hhmm % 100 < 60;
}

bool deck_focus_history_valid(const deck_focus_history_t *h)
{
    struct tm monday;
    uint32_t expected[DECK_FOCUS_WEEK_DAYS];
    uint8_t i, j;
    if (h == NULL || h->cycle_position > 3 || h->recent_count > DECK_FOCUS_RECENTS)
        return false;
    if (h->week_key == 0) {
        if (h->recent_count != 0) return false;
        for (i = 0; i < DECK_FOCUS_WEEK_DAYS; i++)
            if (h->days[i].date_key || h->days[i].minutes || h->days[i].sessions) return false;
        return true;
    }
    if (!parse_date_key(h->week_key, &monday) || monday.tm_wday != 1) return false;
    for (i = 0; i < DECK_FOCUS_WEEK_DAYS; i++) {
        struct tm day = monday;
        const deck_focus_day_t *d = &h->days[i];
        day.tm_mday += i;
        if (mktime(&day) == (time_t)-1) return false;
        expected[i] = date_key(&day);
        if (d->date_key == 0) {
            if (d->minutes || d->sessions || d->best_minutes || d->best_hhmm) return false;
            continue;
        }
        if (d->date_key != expected[i] || d->sessions == 0 ||
            d->minutes < (uint32_t)d->sessions * 15u ||
            d->minutes > (uint32_t)d->sessions * 45u ||
            (d->best_minutes != 15 && d->best_minutes != 25 && d->best_minutes != 45) ||
            !hhmm_valid(d->best_hhmm)) return false;
    }
    for (i = 0; i < h->recent_count; i++) {
        const deck_focus_recent_t *r = &h->recent[i];
        bool found = false;
        if ((r->minutes != 15 && r->minutes != 25 && r->minutes != 45) ||
            !hhmm_valid(r->hhmm)) return false;
        for (j = 0; j < DECK_FOCUS_WEEK_DAYS; j++)
            if (r->date_key == expected[j]) found = true;
        if (!found) return false;
    }
    return true;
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

static bool rebase_history_week(deck_focus_history_t *history, uint32_t week)
{
    struct tm old_monday;
    struct tm new_monday;
    uint32_t old_dates[DECK_FOCUS_WEEK_DAYS];
    uint32_t new_dates[DECK_FOCUS_WEEK_DAYS];
    uint8_t i;
    uint8_t j;

    if (!parse_date_key(history->week_key, &old_monday) ||
        !parse_date_key(week, &new_monday)) return false;
    for (i = 0; i < DECK_FOCUS_WEEK_DAYS; i++) {
        struct tm old_day = old_monday;
        struct tm new_day = new_monday;
        old_day.tm_mday += i;
        new_day.tm_mday += i;
        if (mktime(&old_day) == (time_t)-1 || mktime(&new_day) == (time_t)-1)
            return false;
        old_dates[i] = date_key(&old_day);
        new_dates[i] = date_key(&new_day);
    }
    for (i = 0; i < DECK_FOCUS_WEEK_DAYS; i++) {
        if (history->days[i].date_key != 0) history->days[i].date_key = new_dates[i];
    }
    for (i = 0; i < history->recent_count; i++) {
        for (j = 0; j < DECK_FOCUS_WEEK_DAYS; j++) {
            if (history->recent[i].date_key == old_dates[j]) {
                history->recent[i].date_key = new_dates[j];
                break;
            }
        }
    }
    history->week_key = week;
    return true;
}

bool deck_focus_prune(deck_focus_attr_t *f, time_t now, bool valid_date)
{
    uint32_t week;
    uint8_t cycle;
    if (f == NULL || !valid_date) return false;
    week = deck_focus_week_key(now);
    if (week < 20200101u || week == f->history.week_key) return false;
    if (week < f->history.week_key) {
        return rebase_history_week(&f->history, week);
    }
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
