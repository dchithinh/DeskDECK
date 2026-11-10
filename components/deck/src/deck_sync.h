#ifndef DECK_SYNC_H
#define DECK_SYNC_H

#include "deck/deck.h"
#include "hal/hal.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DECK_SYNC_DEBOUNCE_MS 1000

bool deck_sync_init(void);
void deck_sync_notify(void);
bool deck_sync_is_persisted_act(deck_act_t act);
bool deck_sync_load_initial(deck_settings_attr_t *out_settings);

#ifdef __cplusplus
}
#endif

#endif /* DECK_SYNC_H */
