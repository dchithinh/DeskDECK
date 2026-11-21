#include "deck_storage_json.h"
#include "deck_focus.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- String and JSON primitive parsing helpers --- */

static const char *find_key_val(const char *json, const char *limit, const char *key)
{
    char needle[64];
    const char *pos;

    if (json == NULL || key == NULL) {
        return NULL;
    }
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    pos = strstr(json, needle);
    if (pos == NULL || (limit != NULL && pos >= limit)) {
        return NULL;
    }
    pos += strlen(needle);
    while (*pos != '\0' && (limit == NULL || pos < limit) &&
           (*pos == ' ' || *pos == '\t' || *pos == ':')) {
        pos++;
    }
    return pos;
}

static bool read_int_lim(const char *json, const char *lim, const char *key, int *val)
{
    const char *pos = find_key_val(json, lim, key);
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

static bool read_bool_lim(const char *json, const char *lim, const char *key, bool *val)
{
    const char *pos = find_key_val(json, lim, key);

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

static bool read_float_lim(const char *json, const char *lim, const char *key, float *val)
{
    const char *pos = find_key_val(json, lim, key);
    char *end = NULL;
    float n;

    if (pos == NULL) {
        return false;
    }
    n = strtof(pos, &end);
    if (end == pos) {
        return false;
    }
    *val = n;
    return true;
}

static bool read_str_lim(const char *json, const char *lim, const char *key, char *out, size_t cap)
{
    const char *pos = find_key_val(json, lim, key);
    size_t i = 0;

    if (pos == NULL || *pos != '"' || out == NULL || cap == 0) {
        return false;
    }
    pos++;
    while (*pos != '\0' && (lim == NULL || pos < lim) && *pos != '"' && (i + 1) < cap) {
        if (*pos == '\\' && *(pos + 1) != '\0') {
            pos++;
        }
        out[i++] = *pos++;
    }
    out[i] = '\0';
    return true;
}

/* --- Attribute Serialization Helpers --- */

static int ser_light_attr(char *b, size_t c, const deck_light_attr_t *a)
{
    return snprintf(b, c, "\"on\": %s, \"brightness\": %u",
                    a->on ? "true" : "false", (unsigned)a->brightness_pct);
}

static int ser_fan_attr(char *b, size_t c, const deck_fan_attr_t *a)
{
    return snprintf(b, c, "\"on\": %s, \"speed\": %u, \"wing\": %u",
                    a->on ? "true" : "false", (unsigned)a->speed, (unsigned)a->wing);
}

static int ser_climate_attr(char *b, size_t c, const deck_climate_attr_t *a)
{
    return snprintf(b, c, "\"temp_c\": %d, \"target_c\": %d", a->temp_c, a->target_c);
}

static int ser_player_attr(char *b, size_t c, const deck_player_attr_t *a)
{
    return snprintf(b, c, "\"playing\": %s", a->playing ? "true" : "false");
}

static int ser_focus_attr(char *b, size_t c, const deck_focus_attr_t *a)
{
    size_t off = 0;
    uint8_t i;
#define FAPP(...) do { \
    int n = snprintf(b + off, c - off, __VA_ARGS__); \
    if (n < 0 || (size_t)n >= c - off) return -1; \
    off += (size_t)n; \
} while (0)
    FAPP("\"settings\":{\"work_min\":%u,\"daily_goal_min\":%u,\"auto_start_breaks\":%s},",
         a->settings.work_min, a->settings.daily_goal_min,
         a->settings.auto_start_breaks ? "true" : "false");
    FAPP("\"timer\":{\"phase\":%u,\"duration_s\":%u,\"remain_s\":%u,\"run\":%s},",
         (unsigned)a->timer.phase, (unsigned)a->timer.len_s,
         (unsigned)a->timer.remain_s, a->timer.run ? "true" : "false");
    FAPP("\"history\":{\"week\":%lu,\"cycle\":%u,\"recent_count\":%u,",
         (unsigned long)a->history.week_key, a->history.cycle_position,
         a->history.recent_count);
    for (i = 0; i < DECK_FOCUS_WEEK_DAYS; i++) {
        const deck_focus_day_t *d = &a->history.days[i];
        FAPP("\"d%u\":[%lu,%u,%u,%u,%u],", i, (unsigned long)d->date_key,
             d->minutes, d->sessions, d->best_minutes, d->best_hhmm);
    }
    for (i = 0; i < DECK_FOCUS_RECENTS; i++) {
        const deck_focus_recent_t *r = &a->history.recent[i];
        FAPP("\"r%u\":[%lu,%u,%u]%s", i, (unsigned long)r->date_key,
             r->hhmm, r->minutes, i + 1 == DECK_FOCUS_RECENTS ? "" : ",");
    }
    FAPP("}");
#undef FAPP
    return (int)off;
}

static int ser_weather_attr(char *b, size_t c, const deck_weather_attr_t *a)
{
    return snprintf(b, c, "\"place\":\"%s\",\"lat\":%.6f,\"lon\":%.6f",
                    a->place, (double)a->lat, (double)a->lon);
}

static int ser_camera_attr(char *b, size_t c, const deck_camera_attr_t *a)
{
    return snprintf(b, c,
                    "\"host\":\"%s\",\"port\":%u,\"path\":\"%s\","
                    "\"username\":\"%s\",\"password\":\"%s\"",
                    a->config.host, (unsigned)a->config.port, a->config.path,
                    a->config.username, a->config.password);
}

static int ser_obj_attr(char *b, size_t c, const deck_obj_t *o)
{
    switch (o->type) {
    case DECK_TYPE_LIGHT:   return ser_light_attr(b, c, &o->attr.light);
    case DECK_TYPE_FAN:     return ser_fan_attr(b, c, &o->attr.fan);
    case DECK_TYPE_CLIMATE: return ser_climate_attr(b, c, &o->attr.climate);
    case DECK_TYPE_PLAYER:  return ser_player_attr(b, c, &o->attr.player);
    case DECK_TYPE_FOCUS:   return ser_focus_attr(b, c, &o->attr.focus);
    case DECK_TYPE_WEATHER: return ser_weather_attr(b, c, &o->attr.weather);
    case DECK_TYPE_CAMERA:  return ser_camera_attr(b, c, &o->attr.camera);
    default:                return snprintf(b, c, "\"empty\": true");
    }
}

static int ser_one_obj(char *b, size_t c, const deck_obj_t *o)
{
    char attr_buf[1024];
    int attr_len = ser_obj_attr(attr_buf, sizeof(attr_buf), o);

    if (attr_len < 0 || (size_t)attr_len >= sizeof(attr_buf)) return -1;
    return snprintf(b, c,
                    "    {\n"
                    "      \"id\": %u,\n"
                    "      \"type\": \"%s\",\n"
                    "      \"name\": \"%s\",\n"
                    "      \"room\": \"%s\",\n"
                    "      \"pinned\": %s,\n"
                    "      \"attr\": { %s }\n"
                    "    }",
                    (unsigned)o->id,
                    deck_type_to_str(o->type),
                    o->name,
                    o->room,
                    o->pinned ? "true" : "false",
                    attr_buf);
}

static int ser_settings_section(char *b, size_t c, const hw_persisted_settings_t *cfg)
{
    size_t off = 0;
    uint8_t i;
    uint8_t n_saved = cfg->wifi_saved_count;
    int n;

#define SAPP(...) do { \
    n = snprintf(b + off, c - off, __VA_ARGS__); \
    if (n < 0 || (size_t)n >= c - off) return -1; \
    off += (size_t)n; \
} while (0)

    if (n_saved > HW_WIFI_SAVED_MAX) {
        n_saved = HW_WIFI_SAVED_MAX;
    }
    SAPP("  \"settings\": {\n"
         "    \"backlight_pct\": %u,\n"
         "    \"sleep_minutes\": %u,\n"
         "    \"idle_minutes\": %u,\n"
         "    \"night_dim\": %s,\n"
         "    \"wifi_ssid\": \"%s\",\n"
         "    \"wifi_pass\": \"%s\",\n"
         "    \"wifi_autoconnect\": %s,\n"
         "    \"wifi_last_ssid\": \"%s\",\n"
         "    \"wifi_saved\": [\n",
         (unsigned)cfg->backlight_pct,
         (unsigned)cfg->sleep_minutes,
         (unsigned)cfg->idle_minutes,
         cfg->night_dim ? "true" : "false",
         cfg->wifi_ssid,
         cfg->wifi_pass,
         cfg->wifi_autoconnect ? "true" : "false",
         cfg->wifi_last_ssid);
    for (i = 0; i < n_saved; i++) {
        SAPP("      {\"ssid\": \"%s\", \"pass\": \"%s\"}%s\n",
             cfg->wifi_saved[i].ssid,
             cfg->wifi_saved[i].pass,
             (i + 1 < n_saved) ? "," : "");
    }
    SAPP("    ]\n  },\n");
#undef SAPP
    return (int)off;
}

size_t deck_storage_to_json(const hw_persisted_settings_t *cfg,
                            const deck_obj_t *objs,
                            uint8_t obj_count,
                            char *buf,
                            size_t cap)
{
    size_t offset = 0;
    int n;
    uint8_t i;
    bool first = true;

    if (cfg == NULL || buf == NULL || cap == 0) {
        return 0;
    }
    n = snprintf(buf, cap, "{\n  \"version\": %u,\n", (unsigned)cfg->version);
    if (n < 0 || (size_t)n >= cap) return 0;
    offset += (size_t)n;

    n = ser_settings_section(buf + offset, cap - offset, cfg);
    if (n < 0 || offset + (size_t)n >= cap) return 0;
    offset += (size_t)n;

    n = snprintf(buf + offset, cap - offset, "  \"objects\": [\n");
    if (n < 0 || offset + (size_t)n >= cap) return 0;
    offset += (size_t)n;

    for (i = 0; i < obj_count; i++) {
        if (objs[i].type == DECK_TYPE_SETTINGS || objs[i].type == DECK_TYPE_NONE) {
            continue;
        }
        if (!first) {
            n = snprintf(buf + offset, cap - offset, ",\n");
            if (n < 0 || offset + (size_t)n >= cap) return 0;
            offset += (size_t)n;
        }
        n = ser_one_obj(buf + offset, cap - offset, &objs[i]);
        if (n < 0 || offset + (size_t)n >= cap) return 0;
        offset += (size_t)n;
        first = false;
    }

    n = snprintf(buf + offset, cap - offset, "\n  ]\n}\n");
    if (n < 0 || offset + (size_t)n >= cap) return 0;
    offset += (size_t)n;

    return offset;
}

/* --- Attribute Deserialization Helpers --- */

static void parse_light_attr(const char *json, const char *lim, deck_light_attr_t *a)
{
    int ival;
    bool bval;

    if (read_bool_lim(json, lim, "on", &bval)) a->on = bval;
    if (read_int_lim(json, lim, "brightness", &ival) && ival >= 0 && ival <= 100) {
        a->brightness_pct = (uint8_t)ival;
    }
}

static void parse_fan_attr(const char *json, const char *lim, deck_fan_attr_t *a)
{
    int ival;
    bool bval;

    if (read_bool_lim(json, lim, "on", &bval)) a->on = bval;
    if (read_int_lim(json, lim, "speed", &ival) && ival >= 0 && ival <= 3) a->speed = (uint8_t)ival;
    if (read_int_lim(json, lim, "wing", &ival) && ival >= 0 && ival <= 3) a->wing = (uint8_t)ival;
}

static void parse_climate_attr(const char *json, const char *lim, deck_climate_attr_t *a)
{
    int ival;

    if (read_int_lim(json, lim, "temp_c", &ival)) a->temp_c = ival;
    if (read_int_lim(json, lim, "target_c", &ival)) a->target_c = ival;
}

static void parse_player_attr(const char *json, const char *lim, deck_player_attr_t *a)
{
    bool bval;

    if (read_bool_lim(json, lim, "playing", &bval)) a->playing = bval;
}

static void parse_focus_attr(const char *json, const char *lim, deck_focus_attr_t *a)
{
    int ival;
    bool bval;
    const char *settings;
    const char *history;
    uint8_t i;

    deck_focus_defaults(a);
    settings = find_key_val(json, lim, "settings");
    history = find_key_val(json, lim, "history");
    if (settings != NULL) {
        if (read_int_lim(settings, history != NULL ? history : lim, "work_min", &ival) &&
            ival >= 0 && ival <= 255 && deck_focus_work_min_ok((uint8_t)ival))
            a->settings.work_min = (uint8_t)ival;
        if (read_int_lim(settings, history != NULL ? history : lim, "daily_goal_min", &ival) &&
            ival >= 30 && ival <= 480 && ival % 30 == 0) a->settings.daily_goal_min = (uint16_t)ival;
        if (read_bool_lim(settings, history != NULL ? history : lim, "auto_start_breaks", &bval))
            a->settings.auto_start_breaks = bval;
    } else if (read_int_lim(json, lim, "duration_s", &ival) &&
               (ival == 900 || ival == 1500 || ival == 2700)) {
        a->settings.work_min = (uint8_t)(ival / 60);
    }
    if (history != NULL) {
        if (read_int_lim(history, lim, "week", &ival) && ival >= 20200101 && ival <= 20991231)
            a->history.week_key = (uint32_t)ival;
        if (read_int_lim(history, lim, "cycle", &ival) && ival >= 0 && ival < 4)
            a->history.cycle_position = (uint8_t)ival;
        if (read_int_lim(history, lim, "recent_count", &ival) && ival >= 0 && ival <= DECK_FOCUS_RECENTS)
            a->history.recent_count = (uint8_t)ival;
        for (i = 0; i < DECK_FOCUS_WEEK_DAYS; i++) {
            char key[8];
            const char *p;
            unsigned long date;
            unsigned min, sessions, best, at;
            snprintf(key, sizeof(key), "d%u", i);
            p = find_key_val(history, lim, key);
            if (p != NULL && sscanf(p, "[%lu,%u,%u,%u,%u]", &date, &min, &sessions, &best, &at) == 5 &&
                date <= 20991231ul && min <= 65535u && sessions <= 65535u && best <= 45u && at <= 2359u) {
                a->history.days[i] = (deck_focus_day_t){ (uint32_t)date, (uint16_t)min,
                    (uint16_t)sessions, (uint8_t)best, (uint16_t)at };
            }
        }
        for (i = 0; i < DECK_FOCUS_RECENTS; i++) {
            char key[8];
            const char *p;
            unsigned long date;
            unsigned at, min;
            snprintf(key, sizeof(key), "r%u", i);
            p = find_key_val(history, lim, key);
            if (p != NULL && sscanf(p, "[%lu,%u,%u]", &date, &at, &min) == 3 &&
                date <= 20991231ul && at <= 2359u && min <= 255u &&
                deck_focus_work_min_ok((uint8_t)min)) {
                a->history.recent[i] = (deck_focus_recent_t){ (uint32_t)date, (uint16_t)at, (uint8_t)min };
            }
        }
    }
    if (!deck_focus_history_valid(&a->history)) memset(&a->history, 0, sizeof(a->history));
    deck_focus_reset_runtime(a);
}

static void parse_weather_attr(const char *json, const char *lim, deck_weather_attr_t *a)
{
    (void)read_str_lim(json, lim, "place", a->place, sizeof(a->place));
    (void)read_float_lim(json, lim, "lat", &a->lat);
    (void)read_float_lim(json, lim, "lon", &a->lon);
    a->live = false;
}

static void parse_camera_attr(const char *json, const char *lim, deck_camera_attr_t *a)
{
    int port;

    (void)read_str_lim(json, lim, "host", a->config.host, sizeof(a->config.host));
    (void)read_str_lim(json, lim, "path", a->config.path, sizeof(a->config.path));
    (void)read_str_lim(json, lim, "username", a->config.username, sizeof(a->config.username));
    (void)read_str_lim(json, lim, "password", a->config.password, sizeof(a->config.password));
    if (read_int_lim(json, lim, "port", &port) && port > 0 && port <= 65535) {
        a->config.port = (uint16_t)port;
    }
}

static void parse_obj_attr(const char *json, const char *lim, deck_obj_t *o)
{
    const char *attr_pos = find_key_val(json, lim, "attr");

    if (attr_pos == NULL) return;
    switch (o->type) {
    case DECK_TYPE_LIGHT:   parse_light_attr(attr_pos, lim, &o->attr.light); break;
    case DECK_TYPE_FAN:     parse_fan_attr(attr_pos, lim, &o->attr.fan); break;
    case DECK_TYPE_CLIMATE: parse_climate_attr(attr_pos, lim, &o->attr.climate); break;
    case DECK_TYPE_PLAYER:  parse_player_attr(attr_pos, lim, &o->attr.player); break;
    case DECK_TYPE_FOCUS:   parse_focus_attr(attr_pos, lim, &o->attr.focus); break;
    case DECK_TYPE_WEATHER: parse_weather_attr(attr_pos, lim, &o->attr.weather); break;
    case DECK_TYPE_CAMERA:  parse_camera_attr(attr_pos, lim, &o->attr.camera); break;
    default: break;
    }
}

static bool parse_one_obj(const char *start, const char *end, deck_obj_t *out)
{
    char type_str[24];
    int ival;
    bool bval;

    if (start == NULL || end == NULL || out == NULL || start >= end) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    if (!read_str_lim(start, end, "type", type_str, sizeof(type_str))) {
        return false;
    }
    out->type = deck_type_from_str(type_str);
    if (out->type == DECK_TYPE_NONE) {
        return false;
    }
    if (read_int_lim(start, end, "id", &ival) && ival > 0 && ival < 256) {
        out->id = (deck_id_t)ival;
    }
    (void)read_str_lim(start, end, "name", out->name, sizeof(out->name));
    (void)read_str_lim(start, end, "room", out->room, sizeof(out->room));
    if (read_bool_lim(start, end, "pinned", &bval)) {
        out->pinned = bval;
    }
    out->seq = 1;
    parse_obj_attr(start, end, out);
    return true;
}

static uint8_t parse_wifi_saved_array(const char *json, const char *lim,
                                     hw_wifi_login_t *out, uint8_t max)
{
    const char *pos = find_key_val(json, lim, "wifi_saved");
    const char *p;
    uint8_t count = 0;

    if (pos == NULL || out == NULL || max == 0) {
        return 0;
    }
    p = strchr(pos, '[');
    if (p == NULL || (lim != NULL && p >= lim)) {
        return 0;
    }
    p++;
    while (*p != '\0' && *p != ']' && (lim == NULL || p < lim) && count < max) {
        const char *item_start = strchr(p, '{');
        const char *item_end;
        int depth;
        bool in_string;
        bool escaped;

        if (item_start == NULL || (lim != NULL && item_start >= lim)) {
            break;
        }
        depth = 0;
        in_string = false;
        escaped = false;
        item_end = item_start;
        for (; *item_end != '\0' && (lim == NULL || item_end < lim); item_end++) {
            if (escaped) {
                escaped = false;
                continue;
            }
            if (*item_end == '\\' && in_string) {
                escaped = true;
                continue;
            }
            if (*item_end == '"') {
                in_string = !in_string;
                continue;
            }
            if (in_string) {
                continue;
            }
            if (*item_end == '{') {
                depth++;
            }
            if (*item_end == '}' && --depth == 0) {
                break;
            }
        }
        if (*item_end == '\0' || (lim != NULL && item_end >= lim)) {
            break;
        }
        (void)read_str_lim(item_start, item_end + 1, "ssid",
                           out[count].ssid, sizeof(out[count].ssid));
        (void)read_str_lim(item_start, item_end + 1, "pass",
                           out[count].pass, sizeof(out[count].pass));
        if (out[count].ssid[0] != '\0') {
            count++;
        }
        p = item_end + 1;
    }
    return count;
}

static void parse_settings_obj(const char *json, hw_persisted_settings_t *out)
{
    const char *set_start = find_key_val(json, NULL, "settings");
    const char *scope = (set_start != NULL) ? set_start : json;
    int ival;
    bool bval;

    if (read_int_lim(json, NULL, "version", &ival) && ival > 0) {
        out->version = (uint16_t)ival;
    }
    if (read_int_lim(scope, NULL, "backlight_pct", &ival) && ival >= 10 && ival <= 100) {
        out->backlight_pct = (uint8_t)ival;
    } else {
        out->backlight_pct = 80;
    }
    if (read_int_lim(scope, NULL, "sleep_minutes", &ival) && ival >= 0 && ival <= 120) {
        out->sleep_minutes = (uint8_t)ival;
    }
    if (read_int_lim(scope, NULL, "idle_minutes", &ival) && ival >= 0 && ival <= 120) {
        out->idle_minutes = (uint8_t)ival;
    }
    if (read_bool_lim(scope, NULL, "night_dim", &bval)) out->night_dim = bval;
    (void)read_str_lim(scope, NULL, "wifi_ssid", out->wifi_ssid, sizeof(out->wifi_ssid));
    (void)read_str_lim(scope, NULL, "wifi_pass", out->wifi_pass, sizeof(out->wifi_pass));
    if (read_bool_lim(scope, NULL, "wifi_autoconnect", &bval)) {
        out->wifi_autoconnect = bval;
    } else {
        out->wifi_autoconnect = true;
    }
    (void)read_str_lim(scope, NULL, "wifi_last_ssid", out->wifi_last_ssid,
                       sizeof(out->wifi_last_ssid));
    out->wifi_saved_count = parse_wifi_saved_array(scope, NULL, out->wifi_saved,
                                                   HW_WIFI_SAVED_MAX);
    if (out->wifi_saved_count == 0 && out->wifi_ssid[0] != '\0') {
        memcpy(out->wifi_saved[0].ssid, out->wifi_ssid, sizeof(out->wifi_saved[0].ssid));
        memcpy(out->wifi_saved[0].pass, out->wifi_pass, sizeof(out->wifi_saved[0].pass));
        out->wifi_saved[0].ssid[sizeof(out->wifi_saved[0].ssid) - 1] = '\0';
        out->wifi_saved[0].pass[sizeof(out->wifi_saved[0].pass) - 1] = '\0';
        out->wifi_saved_count = 1;
        if (out->wifi_last_ssid[0] == '\0') {
            memcpy(out->wifi_last_ssid, out->wifi_ssid, sizeof(out->wifi_last_ssid));
            out->wifi_last_ssid[sizeof(out->wifi_last_ssid) - 1] = '\0';
        }
    }
}

static uint8_t parse_objects_array(const char *json, deck_obj_t *out_objs, uint8_t max_objs)
{
    const char *arr_pos = find_key_val(json, NULL, "objects");
    const char *p;
    uint8_t count = 0;

    if (arr_pos == NULL || out_objs == NULL || max_objs == 0) return 0;
    p = strchr(arr_pos, '[');
    if (p == NULL) return 0;
    p++;

    while (*p != '\0' && *p != ']' && count < max_objs) {
        const char *item_start = strchr(p, '{');
        const char *item_end;
        if (item_start == NULL) break;
        {
            int depth = 0;
            bool in_string = false;
            bool escaped = false;
            item_end = item_start;
            for (; *item_end != '\0'; item_end++) {
                if (escaped) { escaped = false; continue; }
                if (*item_end == '\\' && in_string) { escaped = true; continue; }
                if (*item_end == '"') { in_string = !in_string; continue; }
                if (in_string) continue;
                if (*item_end == '{') depth++;
                if (*item_end == '}' && --depth == 0) break;
            }
            if (*item_end == '\0') break;
        }
        if (parse_one_obj(item_start, item_end + 1, &out_objs[count])) {
            count++;
        }
        p = item_end + 1;
    }
    return count;
}

static bool json_structure_complete(const char *json)
{
    int objects = 0;
    int arrays = 0;
    bool in_string = false;
    bool escaped = false;
    const char *p = json;
    while (*p != '\0' && isspace((unsigned char)*p)) p++;
    if (*p++ != '{') return false;
    objects = 1;
    for (; *p != '\0'; p++) {
        if (escaped) { escaped = false; continue; }
        if (*p == '\\' && in_string) { escaped = true; continue; }
        if (*p == '"') { in_string = !in_string; continue; }
        if (in_string) continue;
        if (*p == '{') objects++;
        else if (*p == '}') {
            if (--objects < 0) return false;
            if (objects == 0) {
                p++;
                while (*p != '\0' && isspace((unsigned char)*p)) p++;
                return arrays == 0 && *p == '\0';
            }
        } else if (*p == '[') arrays++;
        else if (*p == ']' && --arrays < 0) return false;
    }
    return false;
}

bool deck_storage_from_json(const char *json,
                            hw_persisted_settings_t *out_cfg,
                            deck_obj_t *out_objs,
                            uint8_t max_objs,
                            uint8_t *out_count)
{
    if (json == NULL || out_cfg == NULL || !json_structure_complete(json)) {
        return false;
    }
    memset(out_cfg, 0, sizeof(*out_cfg));
    out_cfg->magic = HW_STORAGE_MAGIC;
    out_cfg->version = HW_STORAGE_VERSION;

    parse_settings_obj(json, out_cfg);

    if (out_objs != NULL && out_count != NULL && max_objs > 0) {
        *out_count = parse_objects_array(json, out_objs, max_objs);
    }
    return true;
}
