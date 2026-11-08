#ifndef HAL_HAL_H
#define HAL_HAL_H

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bool available;
    float temperature_c;
    float humidity_rh;
} hw_climate_t;

typedef struct {
    bool available;
    float battery_pct;
    bool dc_present;
} hw_power_t;

bool hw_init(void);
void hw_backlight_set(uint8_t pct);
uint8_t hw_backlight_get(void);
void hw_audio_beep(void);
bool hw_climate_read(hw_climate_t *out);
bool hw_power_read(hw_power_t *out);
bool hw_clock_get(time_t *out);
bool hw_clock_set(time_t now);
bool hw_display_ready(void);

#ifdef __cplusplus
}
#endif

#endif
