#include "deck_storage_json.h"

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
    return snprintf(b, c, "\"duration_s\": %u, \"remain_s\": %u",
                    (unsigned)a->len_s, (unsigned)a->remain_s);
}

static int ser_weather_attr(char *b, size_t c, const deck_weather_attr_t *a)
{
    return snprintf(b, c, "\"temp_c\": %d", a->temp_c);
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
    default:                return snprintf(b, c, "\"empty\": true");
    }
}

static int ser_one_obj(char *b, size_t c, const deck_obj_t *o)
{
    char attr_buf[128];

    (void)ser_obj_attr(attr_buf, sizeof(attr_buf), o);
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
    return snprintf(b, c,
                    "  \"settings\": {\n"
                    "    \"backlight_pct\": %u,\n"
                    "    \"sleep_minutes\": %u,\n"
                    "    \"night_dim\": %s,\n"
                    "    \"wifi_ssid\": \"%s\",\n"
                    "    \"wifi_pass\": \"%s\",\n"
                    "    \"wifi_autoconnect\": %s\n"
                    "  },\n",
                    (unsigned)cfg->backlight_pct,
                    (unsigned)cfg->sleep_minutes,
                    cfg->night_dim ? "true" : "false",
                    cfg->wifi_ssid,
                    cfg->wifi_pass,
                    cfg->wifi_autoconnect ? "true" : "false");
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

    if (read_int_lim(json, lim, "duration_s", &ival) && ival > 0) a->len_s = (uint16_t)ival;
    if (read_int_lim(json, lim, "remain_s", &ival)) a->remain_s = (uint16_t)ival;
}

static void parse_weather_attr(const char *json, const char *lim, deck_weather_attr_t *a)
{
    int ival;

    if (read_int_lim(json, lim, "temp_c", &ival)) a->temp_c = ival;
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
    if (read_bool_lim(scope, NULL, "night_dim", &bval)) out->night_dim = bval;
    (void)read_str_lim(scope, NULL, "wifi_ssid", out->wifi_ssid, sizeof(out->wifi_ssid));
    (void)read_str_lim(scope, NULL, "wifi_pass", out->wifi_pass, sizeof(out->wifi_pass));
    if (read_bool_lim(scope, NULL, "wifi_autoconnect", &bval)) {
        out->wifi_autoconnect = bval;
    } else {
        out->wifi_autoconnect = true;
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
        item_end = strchr(item_start, '}');
        if (item_end == NULL) break;
        /* Look for nested attr close brace if present */
        if (strstr(item_start, "\"attr\"") != NULL && strstr(item_start, "\"attr\"") < item_end) {
            const char *next_brace = strchr(item_end + 1, '}');
            if (next_brace != NULL) item_end = next_brace;
        }
        if (parse_one_obj(item_start, item_end + 1, &out_objs[count])) {
            count++;
        }
        p = item_end + 1;
    }
    return count;
}

bool deck_storage_from_json(const char *json,
                            hw_persisted_settings_t *out_cfg,
                            deck_obj_t *out_objs,
                            uint8_t max_objs,
                            uint8_t *out_count)
{
    if (json == NULL || out_cfg == NULL) {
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
