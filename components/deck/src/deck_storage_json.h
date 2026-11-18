#ifndef DECK_STORAGE_JSON_H
#define DECK_STORAGE_JSON_H

#include "deck/deck.h"
#include "hal/hal.h"
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DECK_STORAGE_JSON_BUF_MAX 16384

/* Serializes settings and all deck objects into formatted JSON */
size_t deck_storage_to_json(const hw_persisted_settings_t *cfg,
                            const deck_obj_t *objs,
                            uint8_t obj_count,
                            char *buf,
                            size_t cap);

/* Deserializes settings and objects from JSON */
bool deck_storage_from_json(const char *json,
                            hw_persisted_settings_t *out_cfg,
                            deck_obj_t *out_objs,
                            uint8_t max_objs,
                            uint8_t *out_count);

#ifdef __cplusplus
}
#endif

#endif /* DECK_STORAGE_JSON_H */
