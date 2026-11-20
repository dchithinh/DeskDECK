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

static uint32_t make_date_key(int year, int month, int day)
{
    return (uint32_t)year * 10000u + (uint32_t)month * 100u + (uint32_t)day;
}

static int month_length(int year, int month)
{
    static const uint8_t days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))) {
        return 29;
    }
    return days[month - 1];
}

static bool split_date_key(uint32_t key, int *year, int *month, int *day)
{
    int y = (int)(key / 10000u);
    int m = (int)((key / 100u) % 100u);
    int d = (int)(key % 100u);

    if (y < 2020 || y > 2099 || m < 1 || m > 12 || d < 1 || d > month_length(y, m)) {
        return false;
    }
    *year = y;
    *month = m;
    *day = d;
    return true;
}

/* Sakamoto: 0 = Sunday. */
static int civil_wday_sun0(int year, int month, int day)
{
    static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };

    if (month < 3) {
        year--;
    }
    return (year + year / 4 - year / 100 + year / 400 + t[month - 1] + day) % 7;
}

static bool add_days_key(uint32_t key, int delta, uint32_t *out)
{
    int year;
    int month;
    int day;
    int dim;

    if (out == NULL || !split_date_key(key, &year, &month, &day)) {
        return false;
    }
    day += delta;
    while (day > (dim = month_length(year, month))) {
        day -= dim;
        month++;
        if (month > 12) {
            month = 1;
            year++;
        }
        if (year > 2099) {
            return false;
        }
    }
    while (day < 1) {
        month--;
        if (month < 1) {
            month = 12;
            year--;
        }
        if (year < 2020) {
            return false;
        }
        day += month_length(year, month);
    }
    *out = make_date_key(year, month, day);
    return true;
}

bool deck_focus_week_days(uint32_t week_key, uint32_t out_days[DECK_FOCUS_WEEK_DAYS])
{
    int year;
    int month;
    int day;
    uint8_t i;

    if (out_days == NULL || !split_date_key(week_key, &year, &month, &day) ||
            civil_wday_sun0(year, month, day) != 1) {
        return false;
    }
    out_days[0] = week_key;
    for (i = 1; i < DECK_FOCUS_WEEK_DAYS; i++) {
        if (!add_days_key(week_key, (int)i, &out_days[i])) {
            return false;
        }
    }
    return true;
}

uint32_t deck_focus_date_key(time_t now)
{
    struct tm t;
    return local_parts(now, &t) ? date_key(&t) : 0;
}

uint32_t deck_focus_week_key(time_t now)
{
    struct tm t;
    uint32_t today;
    uint32_t monday;
    int year;
    int month;
    int day;

    if (!local_parts(now, &t)) {
        return 0;
    }
    today = date_key(&t);
    if (!split_date_key(today, &year, &month, &day)) {
        return 0;
    }
    if (!add_days_key(today, -((civil_wday_sun0(year, month, day) + 6) % 7), &monday)) {
        return 0;
    }
    return monday;
}

static bool hhmm_valid(uint16_t hhmm)
{
    return hhmm / 100 < 24 && hhmm % 100 < 60;
}

bool deck_focus_history_valid(const deck_focus_history_t *h)
{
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
    if (!deck_focus_week_days(h->week_key, expected)) return false;
    for (i = 0; i < DECK_FOCUS_WEEK_DAYS; i++) {
        const deck_focus_day_t *d = &h->days[i];
        if (d->date_key == 0) {
            if (d->minutes || d->sessions || d->best_minutes || d->best_hhmm) return false;
            continue;
        }
        if (d->date_key != expected[i] || d->sessions == 0 ||
            d->minutes < (uint32_t)d->sessions * 15u ||
            d->minutes > (uint32_t)d->sessions * 45u ||
            !deck_focus_work_min_ok(d->best_minutes) ||
            !hhmm_valid(d->best_hhmm)) return false;
    }
    for (i = 0; i < h->recent_count; i++) {
        const deck_focus_recent_t *r = &h->recent[i];
        bool found = false;
        if (!deck_focus_work_min_ok(r->minutes) || !hhmm_valid(r->hhmm)) return false;
        for (j = 0; j < DECK_FOCUS_WEEK_DAYS; j++)
            if (r->date_key == expected[j]) found = true;
        if (!found) return false;
    }
    return true;
}

bool deck_focus_work_min_ok(uint8_t work_min)
{
    return work_min == 15 || work_min == 25 || work_min == 45;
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
        if (arg == NULL || !deck_focus_work_min_ok(arg->u8)) return false;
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

static bool week_is_soon_after(uint32_t stored, uint32_t now_week)
{
    uint8_t i;
    uint32_t next;

    if (stored == 0 || now_week == stored) {
        return false;
    }
    next = stored;
    for (i = 1; i <= 8; i++) {
        if (!add_days_key(stored, (int)i * 7, &next)) {
            return false;
        }
        if (next == now_week) {
            return true;
        }
    }
    return false;
}

bool deck_focus_prune(deck_focus_attr_t *f, time_t now, bool valid_date)
{
    uint32_t week;
    uint32_t days[DECK_FOCUS_WEEK_DAYS];
    uint8_t cycle;
    if (f == NULL || !valid_date) return false;
    week = deck_focus_week_key(now);
    if (week < 20200101u || week == f->history.week_key) return false;
    /* Clock behind a real stored week (boot RTC/NTP) must not rebase or wipe.
     * An invalid leftover week_key is replaced so sessions can record again. */
    if (f->history.week_key != 0 && week < f->history.week_key) {
        if (deck_focus_week_days(f->history.week_key, days)) {
            return false;
        }
    } else if (f->history.week_key != 0 &&
               deck_focus_week_days(f->history.week_key, days) &&
               !week_is_soon_after(f->history.week_key, week)) {
        /* Far-ahead boot clocks must not look like a week rollover. */
        return false;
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
    uint32_t days[DECK_FOCUS_WEEK_DAYS];
    uint32_t dk;
    deck_focus_day_t *d;
    uint16_t hhmm;
    uint8_t i;
    if (!valid_date || !local_parts(now, &t)) return;
    week = deck_focus_week_key(now);
    if (week < 20200101u) return;
    if (f->history.week_key != week) {
        uint8_t cycle = f->history.cycle_position;

        memset(&f->history, 0, sizeof(f->history));
        f->history.week_key = week;
        f->history.cycle_position = cycle;
    }
    if (!deck_focus_week_days(f->history.week_key, days)) return;
    dk = date_key(&t);
    for (i = 0; i < DECK_FOCUS_WEEK_DAYS; i++) {
        if (days[i] == dk) {
            break;
        }
    }
    if (i >= DECK_FOCUS_WEEK_DAYS) return;
    d = &f->history.days[i];
    hhmm = (uint16_t)(t.tm_hour * 100 + t.tm_min);
    d->date_key = dk;
    d->minutes += f->settings.work_min;
    d->sessions++;
    if (f->settings.work_min > d->best_minutes) {
        d->best_minutes = f->settings.work_min;
        d->best_hhmm = hhmm;
    }
    if (f->history.recent_count < DECK_FOCUS_RECENTS) f->history.recent_count++;
    for (i = f->history.recent_count - 1; i > 0; --i) f->history.recent[i] = f->history.recent[i - 1];
    f->history.recent[0].date_key = dk;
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
