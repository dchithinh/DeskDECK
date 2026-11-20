#ifndef DECK_FOCUS_H
#define DECK_FOCUS_H

#include "deck/deck.h"
#include <time.h>

typedef enum {
    DECK_FOCUS_COMPLETE_NONE = 0,
    DECK_FOCUS_COMPLETE_WORK,
    DECK_FOCUS_COMPLETE_SHORT_BREAK,
    DECK_FOCUS_COMPLETE_LONG_BREAK,
} deck_focus_complete_t;

void deck_focus_defaults(deck_focus_attr_t *focus);
void deck_focus_reset_runtime(deck_focus_attr_t *focus);
bool deck_focus_apply(deck_focus_attr_t *focus, deck_act_t act, const deck_act_arg_t *arg);
bool deck_focus_prune(deck_focus_attr_t *focus, time_t now, bool valid_date);
bool deck_focus_work_min_ok(uint8_t work_min);
bool deck_focus_history_valid(const deck_focus_history_t *history);
deck_focus_complete_t deck_focus_tick(deck_focus_attr_t *focus, time_t now, bool valid_date);
uint32_t deck_focus_date_key(time_t now);
uint32_t deck_focus_week_key(time_t now);
bool deck_focus_week_days(uint32_t week_key, uint32_t out_days[DECK_FOCUS_WEEK_DAYS]);

#endif
