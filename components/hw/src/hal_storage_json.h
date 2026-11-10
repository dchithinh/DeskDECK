#ifndef HAL_STORAGE_JSON_H
#define HAL_STORAGE_JSON_H

#include "hal/hal.h"
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HW_STORAGE_JSON_BUF_MAX 512

size_t hw_settings_to_json(const hw_persisted_settings_t *cfg, char *buf, size_t cap);
bool hw_settings_from_json(const char *json, hw_persisted_settings_t *out);

#ifdef __cplusplus
}
#endif

#endif /* HAL_STORAGE_JSON_H */
