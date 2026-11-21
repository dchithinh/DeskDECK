#include "hal_storage_json.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *find_val_start(const char *json, const char *key)
{
    char needle[64];
    const char *pos;

    if (json == NULL || key == NULL) {
        return NULL;
    }
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    pos = strstr(json, needle);
    if (pos == NULL) {
        return NULL;
    }
    pos += strlen(needle);
    while (*pos != '\0' && (*pos == ' ' || *pos == '\t' || *pos == ':')) {
        pos++;
    }
    return pos;
}

static bool json_read_int(const char *json, const char *key, int *val)
{
    const char *pos = find_val_start(json, key);
    char *end = NULL;
    long n;

    if (pos == NULL) {
        return false;
    }
    n = strtol(pos, &end, 10);
    if (end == pos) {
        return false;
    }
    *val = (int)n;
    return true;
}

static bool json_read_bool(const char *json, const char *key, bool *val)
{
    const char *pos = find_val_start(json, key);

    if (pos == NULL) {
        return false;
    }
    if (strncmp(pos, "true", 4) == 0) {
        *val = true;
        return true;
    }
    if (strncmp(pos, "false", 5) == 0) {
        *val = false;
        return true;
    }
    return false;
}

static bool json_read_str(const char *json, const char *key, char *out, size_t cap)
{
    const char *pos = find_val_start(json, key);
    size_t i = 0;

    if (pos == NULL || *pos != '"' || out == NULL || cap == 0) {
        return false;
    }
    pos++; /* skip open quote */
    while (*pos != '\0' && *pos != '"' && (i + 1) < cap) {
        if (*pos == '\\' && *(pos + 1) != '\0') {
            pos++;
        }
        out[i++] = *pos++;
    }
    out[i] = '\0';
    return true;
}

size_t hw_settings_to_json(const hw_persisted_settings_t *cfg, char *buf, size_t cap)
{
    int n;

    if (cfg == NULL || buf == NULL || cap == 0) {
        return 0;
    }
    n = snprintf(buf, cap,
                 "{\n"
                 "  \"version\": %u,\n"
                 "  \"backlight_pct\": %u,\n"
                 "  \"sleep_minutes\": %u,\n"
                 "  \"idle_minutes\": %u,\n"
                 "  \"night_dim\": %s,\n"
                 "  \"wifi_ssid\": \"%s\",\n"
                 "  \"wifi_pass\": \"%s\",\n"
                 "  \"wifi_autoconnect\": %s\n"
                 "}\n",
                 (unsigned)cfg->version,
                 (unsigned)cfg->backlight_pct,
                 (unsigned)cfg->sleep_minutes,
                 (unsigned)cfg->idle_minutes,
                 cfg->night_dim ? "true" : "false",
                 cfg->wifi_ssid,
                 cfg->wifi_pass,
                 cfg->wifi_autoconnect ? "true" : "false");

    if (n < 0 || (size_t)n >= cap) {
        return 0;
    }
    return (size_t)n;
}

bool hw_settings_from_json(const char *json, hw_persisted_settings_t *out)
{
    int ival;
    bool bval;

    if (json == NULL || out == NULL) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    out->magic = HW_STORAGE_MAGIC;
    out->version = HW_STORAGE_VERSION;

    if (json_read_int(json, "version", &ival) && ival > 0) {
        out->version = (uint16_t)ival;
    }
    if (json_read_int(json, "backlight_pct", &ival) && ival >= 10 && ival <= 100) {
        out->backlight_pct = (uint8_t)ival;
    } else {
        out->backlight_pct = 80;
    }
    if (json_read_int(json, "sleep_minutes", &ival) && ival >= 0 && ival <= 120) {
        out->sleep_minutes = (uint8_t)ival;
    }
    if (json_read_int(json, "idle_minutes", &ival) && ival >= 0 && ival <= 120) {
        out->idle_minutes = (uint8_t)ival;
    }
    if (json_read_bool(json, "night_dim", &bval)) {
        out->night_dim = bval;
    }
    (void)json_read_str(json, "wifi_ssid", out->wifi_ssid, sizeof(out->wifi_ssid));
    (void)json_read_str(json, "wifi_pass", out->wifi_pass, sizeof(out->wifi_pass));
    if (json_read_bool(json, "wifi_autoconnect", &bval)) {
        out->wifi_autoconnect = bval;
    } else {
        out->wifi_autoconnect = true;
    }
    return true;
}
