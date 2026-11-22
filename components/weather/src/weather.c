#include "weather/weather.h"

#include "esp_log.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(WEATHER_LIVE_HTTP) || !defined(UI_SIM)
#define WEATHER_WORKER 1
#endif

#ifdef WEATHER_LIVE_HTTP
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#elif !defined(UI_SIM)
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#endif

static const char *TAG = "weather";

#ifdef UI_SIM
static const char *s_mock_forecast;
static const char k_mock_geocode[] =
    "{\"results\":["
    "{\"name\":\"Ho Chi Minh City\",\"latitude\":10.823,\"longitude\":106.6297},"
    "{\"name\":\"Hanoi\",\"latitude\":21.0285,\"longitude\":105.8542}"
    "]}";
static const char *s_mock_geocode = k_mock_geocode;
#endif

static weather_geocode_hit_t s_hits[WEATHER_GEOCODE_MAX];
static uint8_t s_hit_n;
static uint32_t s_geo_seq;
static bool s_geo_busy;
static bool s_wifi_up;
static bool s_forecast_pending;
static uint32_t s_forecast_req_seq;
static char s_query[DECK_WEATHER_PLACE_LEN];

#ifdef WEATHER_WORKER
#define WEATHER_HTTP_TIMEOUT_MS 10000
#define WEATHER_BODY_MAX 16384

static volatile bool s_geo_pending;
static int64_t s_last_forecast_ms;
#ifdef WEATHER_LIVE_HTTP
static CRITICAL_SECTION s_cs;
static HANDLE s_thread;
static bool s_cs_ready;
#else
static SemaphoreHandle_t s_lock;
static TaskHandle_t s_task;
#endif
#endif

static const char *skip_ws(const char *p)
{
    while (p != NULL && *p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    return p;
}

static const char *find_key(const char *json, const char *key)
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
    pos = skip_ws(pos);
    if (*pos != ':') {
        return NULL;
    }
    return skip_ws(pos + 1);
}

static bool read_number(const char *json, const char *key, double *out)
{
    const char *pos = find_key(json, key);
    char *end = NULL;
    double n;

    if (pos == NULL || out == NULL) {
        return false;
    }
    n = strtod(pos, &end);
    if (end == pos) {
        return false;
    }
    *out = n;
    return true;
}

static bool read_string(const char *json, const char *key, char *out, size_t cap)
{
    const char *pos = find_key(json, key);
    size_t i = 0;

    if (pos == NULL || *pos != '"' || out == NULL || cap == 0) {
        return false;
    }
    pos++;
    while (*pos != '\0' && *pos != '"' && (i + 1) < cap) {
        if (*pos == '\\' && pos[1] != '\0') {
            pos++;
        }
        out[i++] = *pos++;
    }
    out[i] = '\0';
    return *pos == '"';
}

static const char *object_end(const char *p)
{
    int depth = 0;
    bool in_str = false;

    if (p == NULL || *p != '{') {
        return NULL;
    }
    for (; *p != '\0'; p++) {
        if (in_str) {
            if (*p == '\\' && p[1] != '\0') {
                p++;
            } else if (*p == '"') {
                in_str = false;
            }
            continue;
        }
        if (*p == '"') {
            in_str = true;
        } else if (*p == '{') {
            depth++;
        } else if (*p == '}') {
            depth--;
            if (depth == 0) {
                return p + 1;
            }
        }
    }
    return NULL;
}

static int8_t round_c(double v)
{
    if (v >= 0.0) {
        return (int8_t)(v + 0.5);
    }
    return (int8_t)(v - 0.5);
}

static int16_t round_c16(double v)
{
    if (v >= 0.0) {
        return (int16_t)(v + 0.5);
    }
    return (int16_t)(v - 0.5);
}

static bool parse_date_key(const char *ymd, uint32_t *key)
{
    int y = 0;
    int m = 0;
    int d = 0;

    if (ymd == NULL || key == NULL) {
        return false;
    }
    if (sscanf(ymd, "%d-%d-%d", &y, &m, &d) != 3 || y < 2020 || y > 2099 ||
        m < 1 || m > 12 || d < 1 || d > 31) {
        return false;
    }
    *key = (uint32_t)(y * 10000 + m * 100 + d);
    return true;
}

static bool parse_string_array(const char *json, const char *key, char out[][16], uint8_t want)
{
    const char *p = find_key(json, key);
    uint8_t i;

    if (p == NULL || *p != '[') {
        return false;
    }
    p++;
    for (i = 0; i < want; i++) {
        size_t n = 0;
        p = skip_ws(p);
        if (*p == ']') {
            return false;
        }
        if (*p != '"') {
            return false;
        }
        p++;
        while (*p != '\0' && *p != '"' && n + 1 < 16) {
            out[i][n++] = *p++;
        }
        out[i][n] = '\0';
        if (*p != '"') {
            return false;
        }
        p++;
        p = skip_ws(p);
        if (i + 1 < want) {
            if (*p != ',') {
                return false;
            }
            p++;
        }
    }
    return true;
}

static bool parse_number_array(const char *json, const char *key, double *out, uint8_t want)
{
    const char *p = find_key(json, key);
    uint8_t i;

    if (p == NULL || *p != '[') {
        return false;
    }
    p++;
    for (i = 0; i < want; i++) {
        char *end = NULL;
        p = skip_ws(p);
        out[i] = strtod(p, &end);
        if (end == p) {
            return false;
        }
        p = skip_ws(end);
        if (i + 1 < want) {
            if (*p != ',') {
                return false;
            }
            p++;
        }
    }
    return true;
}

int weather_format_forecast_url(char *buf, size_t cap, float lat, float lon)
{
    if (buf == NULL || cap == 0) {
        return -1;
    }
    return snprintf(buf, cap,
                    "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
                    "&current=temperature_2m,relative_humidity_2m,apparent_temperature,"
                    "weather_code,wind_speed_10m,is_day&daily=weather_code,temperature_2m_max,"
                    "temperature_2m_min&timezone=auto",
                    (double)lat, (double)lon);
}

bool weather_parse_forecast(const char *json, deck_weather_attr_t *out)
{
    const char *cur;
    const char *cur_lim;
    char current_buf[384];
    char daily_buf[1024];
    const char *daily;
    const char *daily_lim;
    double temp = 0;
    double feels = 0;
    double humidity = 0;
    double wind = 0;
    double code = 0;
    char dates[DECK_WEATHER_DAYS][16];
    double highs[DECK_WEATHER_DAYS];
    double lows[DECK_WEATHER_DAYS];
    double codes[DECK_WEATHER_DAYS];
    uint8_t i;
    size_t n;

    if (json == NULL || out == NULL) {
        return false;
    }
    cur = find_key(json, "current");
    if (cur == NULL || *cur != '{') {
        return false;
    }
    cur_lim = object_end(cur);
    if (cur_lim == NULL || (size_t)(cur_lim - cur) >= sizeof(current_buf)) {
        return false;
    }
    n = (size_t)(cur_lim - cur);
    memcpy(current_buf, cur, n);
    current_buf[n] = '\0';
    if (!read_number(current_buf, "temperature_2m", &temp) ||
        !read_number(current_buf, "apparent_temperature", &feels) ||
        !read_number(current_buf, "relative_humidity_2m", &humidity) ||
        !read_number(current_buf, "wind_speed_10m", &wind) ||
        !read_number(current_buf, "weather_code", &code)) {
        return false;
    }

    daily = find_key(json, "daily");
    if (daily == NULL || *daily != '{') {
        return false;
    }
    daily_lim = object_end(daily);
    if (daily_lim == NULL || (size_t)(daily_lim - daily) >= sizeof(daily_buf)) {
        return false;
    }
    n = (size_t)(daily_lim - daily);
    memcpy(daily_buf, daily, n);
    daily_buf[n] = '\0';
    if (!parse_string_array(daily_buf, "time", dates, DECK_WEATHER_DAYS) ||
        !parse_number_array(daily_buf, "temperature_2m_max", highs, DECK_WEATHER_DAYS) ||
        !parse_number_array(daily_buf, "temperature_2m_min", lows, DECK_WEATHER_DAYS) ||
        !parse_number_array(daily_buf, "weather_code", codes, DECK_WEATHER_DAYS)) {
        return false;
    }

    memset(out, 0, sizeof(*out));
    out->temp_c = round_c16(temp);
    out->feels_c = round_c16(feels);
    if (humidity < 0.0) {
        humidity = 0.0;
    }
    if (humidity > 100.0) {
        humidity = 100.0;
    }
    out->humidity = (uint8_t)(humidity + 0.5);
    if (wind < 0.0) {
        wind = 0.0;
    }
    if (wind > 255.0) {
        wind = 255.0;
    }
    out->wind_kmh = (uint8_t)(wind + 0.5);
    out->code = (uint16_t)(code + 0.5);
    {
        double day = 1.0;

        if (read_number(current_buf, "is_day", &day)) {
            out->is_day = (day != 0.0);
        } else {
            out->is_day = true;
        }
    }
    for (i = 0; i < DECK_WEATHER_DAYS; i++) {
        if (!parse_date_key(dates[i], &out->days[i].date_key)) {
            return false;
        }
        out->days[i].high_c = round_c(highs[i]);
        out->days[i].low_c = round_c(lows[i]);
        out->days[i].code = (uint16_t)(codes[i] + 0.5);
    }
    return true;
}

bool weather_query_matches(const char *name, const char *query)
{
    char folded_name[DECK_WEATHER_PLACE_LEN];
    char folded_query[DECK_WEATHER_PLACE_LEN];
    size_t i;
    size_t n;
    const char *q;

    if (name == NULL) {
        return false;
    }
    if (query == NULL) {
        return true;
    }
    for (i = 0; name[i] != '\0' && i + 1 < sizeof(folded_name); i++) {
        folded_name[i] = (char)tolower((unsigned char)name[i]);
    }
    folded_name[i] = '\0';
    for (i = 0; query[i] != '\0' && i + 1 < sizeof(folded_query); i++) {
        folded_query[i] = (char)tolower((unsigned char)query[i]);
    }
    folded_query[i] = '\0';
    q = folded_query;
    while (*q == ' ') {
        q++;
    }
    n = strlen(q);
    while (n > 0 && q[n - 1] == ' ') {
        n--;
    }
    if (n == 0) {
        return true;
    }
    {
        char needle[DECK_WEATHER_PLACE_LEN];

        if (n >= sizeof(needle)) {
            n = sizeof(needle) - 1;
        }
        memcpy(needle, q, n);
        needle[n] = '\0';
        return strstr(folded_name, needle) != NULL;
    }
}

bool weather_parse_geocode(const char *json, weather_geocode_hit_t *hits, uint8_t cap,
                           uint8_t *count)
{
    const char *p;
    uint8_t n = 0;

    if (json == NULL || hits == NULL || count == NULL || cap == 0) {
        return false;
    }
    p = find_key(json, "results");
    if (p == NULL || *p != '[') {
        return false;
    }
    p++;
    memset(hits, 0, sizeof(hits[0]) * cap);
    for (;;) {
        const char *end;
        char obj[1024];
        size_t len;
        double lat = 0;
        double lon = 0;

        p = skip_ws(p);
        if (*p == ']' || *p == '\0') {
            break;
        }
        if (*p == ',') {
            p++;
            continue;
        }
        if (*p != '{') {
            return false;
        }
        end = object_end(p);
        if (end == NULL) {
            return false;
        }
        if (n < cap) {
            len = (size_t)(end - p);
            if (len >= sizeof(obj)) {
                p = end;
                continue;
            }
            memcpy(obj, p, len);
            obj[len] = '\0';
            if (!read_string(obj, "name", hits[n].name, sizeof(hits[n].name)) ||
                !read_number(obj, "latitude", &lat) ||
                !read_number(obj, "longitude", &lon)) {
                return false;
            }
            hits[n].lat = (float)lat;
            hits[n].lon = (float)lon;
            n++;
        }
        p = end;
    }
    *count = n;
    return n > 0;
}

bool weather_apply_forecast_json(deck_id_t id, const char *json)
{
    deck_weather_attr_t snap;

    if (!weather_parse_forecast(json, &snap)) {
        return false;
    }
    return deck_weather_apply_snapshot(id, &snap);
}

weather_kind_t weather_kind_from_code(uint16_t code)
{
    if (code <= 1) {
        return WEATHER_KIND_SUN;
    }
    if (code <= 3) {
        return WEATHER_KIND_CLOUD;
    }
    if (code >= 71 && code <= 77) {
        return WEATHER_KIND_SNOW;
    }
    if (code >= 95) {
        return WEATHER_KIND_STORM;
    }
    if (code >= 51) {
        return WEATHER_KIND_RAIN;
    }
    return WEATHER_KIND_CLOUD;
}

uint32_t weather_kind_orb_color(weather_kind_t kind)
{
    switch (kind) {
    case WEATHER_KIND_RAIN:
        return 0x7A96AA;
    case WEATHER_KIND_STORM:
        return 0x6A6580;
    case WEATHER_KIND_SNOW:
        return 0xD7E3E8;
    case WEATHER_KIND_SUN:
    case WEATHER_KIND_CLOUD:
    default:
        return 0xD6F66F;
    }
}

uint32_t weather_kind_orb_color_for(weather_kind_t kind, bool is_day)
{
    if (is_day) {
        return weather_kind_orb_color(kind);
    }
    switch (kind) {
    case WEATHER_KIND_RAIN:
        return 0x6E96B0;
    case WEATHER_KIND_STORM:
        return 0x786CA8;
    case WEATHER_KIND_SNOW:
        return 0xD2E0E6;
    case WEATHER_KIND_SUN:
        return 0xF0E2A8;
    case WEATHER_KIND_CLOUD:
    default:
        return 0xE8D896;
    }
}

const char *weather_kind_label(weather_kind_t kind)
{
    switch (kind) {
    case WEATHER_KIND_SUN:
        return "Clear";
    case WEATHER_KIND_RAIN:
        return "Rain";
    case WEATHER_KIND_STORM:
        return "Storm";
    case WEATHER_KIND_SNOW:
        return "Snow";
    case WEATHER_KIND_CLOUD:
    default:
        return "Partly cloudy";
    }
}

static void hits_lock(void)
{
#ifdef WEATHER_WORKER
#ifdef WEATHER_LIVE_HTTP
    if (s_cs_ready) {
        EnterCriticalSection(&s_cs);
    }
#else
    if (s_lock != NULL) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
    }
#endif
#endif
}

static void hits_unlock(void)
{
#ifdef WEATHER_WORKER
#ifdef WEATHER_LIVE_HTTP
    if (s_cs_ready) {
        LeaveCriticalSection(&s_cs);
    }
#else
    if (s_lock != NULL) {
        xSemaphoreGive(s_lock);
    }
#endif
#endif
}

static void publish_hits(const weather_geocode_hit_t *hits, uint8_t n)
{
    hits_lock();
    memset(s_hits, 0, sizeof(s_hits));
    s_hit_n = 0;
    if (hits != NULL && n > 0) {
        if (n > WEATHER_GEOCODE_MAX) {
            n = WEATHER_GEOCODE_MAX;
        }
        memcpy(s_hits, hits, sizeof(hits[0]) * n);
        s_hit_n = n;
    }
    s_geo_busy = false;
    s_geo_seq++;
    hits_unlock();
    ESP_LOGI(TAG, "geocode done q='%s' hits=%u", s_query, (unsigned)n);
}

static void apply_geocode_json(const char *json, const char *query, bool filter)
{
    weather_geocode_hit_t parsed[WEATHER_GEOCODE_MAX];
    weather_geocode_hit_t kept[WEATHER_GEOCODE_MAX];
    uint8_t n = 0;
    uint8_t k = 0;
    uint8_t i;

    if (json == NULL || !weather_parse_geocode(json, parsed, WEATHER_GEOCODE_MAX, &n)) {
        ESP_LOGW(TAG, "geocode parse empty q='%s'", query != NULL ? query : "");
        publish_hits(NULL, 0);
        return;
    }
    if (!filter) {
        publish_hits(parsed, n);
        return;
    }
    for (i = 0; i < n; i++) {
        if (weather_query_matches(parsed[i].name, query)) {
            kept[k++] = parsed[i];
        }
    }
    publish_hits(kept, k);
}

void weather_geocode_request(const char *query)
{
    size_t i = 0;

    hits_lock();
    s_query[0] = '\0';
    if (query != NULL) {
        while (query[i] != '\0' && i + 1 < sizeof(s_query)) {
            s_query[i] = query[i];
            i++;
        }
        s_query[i] = '\0';
    }
    s_geo_busy = true;
    s_geo_seq++;
    hits_unlock();
    ESP_LOGI(TAG, "geocode request q='%s'", s_query);

#ifdef WEATHER_WORKER
    s_geo_pending = true;
#else
    apply_geocode_json(s_mock_geocode, s_query, true);
#endif
}

bool weather_geocode_busy(void)
{
    return s_geo_busy;
}

uint32_t weather_geocode_seq(void)
{
    return s_geo_seq;
}

uint8_t weather_geocode_copy(weather_geocode_hit_t *hits, uint8_t cap)
{
    uint8_t n = 0;

    if (hits == NULL || cap == 0) {
        return 0;
    }
    hits_lock();
    n = s_hit_n;
    if (n > cap) {
        n = cap;
    }
    if (n > 0) {
        memcpy(hits, s_hits, sizeof(hits[0]) * n);
    }
    hits_unlock();
    return n;
}

void weather_request_forecast(void)
{
    if (!s_forecast_pending) {
        s_forecast_req_seq++;
    }
    s_forecast_pending = true;
    ESP_LOGI(TAG, "forecast queued");
}

bool weather_should_fetch_forecast(bool pending, bool wifi_up, int64_t last_ms, int64_t now_ms)
{
    if (!wifi_up) {
        return false;
    }
    if (last_ms > 0 && (now_ms - last_ms) < (30 * 1000)) {
        return false;
    }
    if (pending) {
        return true;
    }
    if (last_ms <= 0) {
        return false;
    }
    return (now_ms - last_ms) >= (20 * 60 * 1000);
}

void weather_on_wifi(bool connected)
{
    if (!connected) {
        s_wifi_up = false;
        deck_weather_invalidate(deck_find(DECK_TYPE_WEATHER));
        return;
    }
    if (!s_wifi_up) {
        s_wifi_up = true;
        s_forecast_pending = true;
        ESP_LOGI(TAG, "wifi up, forecast queued");
    }
}

void weather_on_wifi_state(deck_wifi_state_t state)
{
    if (state == DECK_WIFI_STATE_CONNECTING) {
        return;
    }
    weather_on_wifi(state == DECK_WIFI_STATE_CONNECTED);
}

bool weather_should_queue_on_view(bool place_set, bool live)
{
    return place_set && !live;
}

bool weather_forecast_pending(void)
{
    return s_forecast_pending;
}

uint32_t weather_forecast_request_seq(void)
{
    return s_forecast_req_seq;
}

#ifdef UI_SIM
void weather_mock_set_forecast(const char *json)
{
    s_mock_forecast = json;
}

void weather_mock_set_geocode(const char *json)
{
    s_mock_geocode = json != NULL ? json : k_mock_geocode;
}

bool weather_fetch_once(deck_id_t id)
{
    if (s_mock_forecast == NULL) {
        return false;
    }
    return weather_apply_forecast_json(id, s_mock_forecast);
}

#ifndef WEATHER_WORKER
void weather_init(void)
{
}
#endif
#endif

#ifdef WEATHER_WORKER

static size_t url_encode(char *dst, size_t cap, const char *src)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t o = 0;

    if (dst == NULL || cap == 0) {
        return 0;
    }
    while (src != NULL && *src != '\0' && o + 1 < cap) {
        unsigned char c = (unsigned char)*src++;

        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' ||
                c == '~') {
            dst[o++] = (char)c;
        } else if (o + 3 < cap) {
            dst[o++] = '%';
            dst[o++] = hex[c >> 4];
            dst[o++] = hex[c & 0x0Fu];
        } else {
            break;
        }
    }
    dst[o] = '\0';
    return o;
}

#ifdef WEATHER_LIVE_HTTP
static bool to_wide(const char *src, WCHAR *dst, int cap)
{
    return MultiByteToWideChar(CP_UTF8, 0, src, -1, dst, cap) > 0;
}

static bool split_https_url(const char *url, char *host, size_t host_cap, char *path,
                            size_t path_cap)
{
    const char *p;
    size_t i = 0;

    if (url == NULL || strncmp(url, "https://", 8) != 0) {
        return false;
    }
    p = url + 8;
    while (*p != '\0' && *p != '/' && i + 1 < host_cap) {
        host[i++] = *p++;
    }
    host[i] = '\0';
    if (*p != '/') {
        return false;
    }
    strncpy(path, p, path_cap - 1);
    path[path_cap - 1] = '\0';
    return host[0] != '\0';
}

static bool http_get(const char *url, char *body, size_t cap)
{
    char host[128];
    char path[384];
    WCHAR host_w[128];
    WCHAR path_w[384];
    HINTERNET session;
    HINTERNET connect;
    HINTERNET request;
    DWORD status = 0;
    DWORD status_size = sizeof(status);
    DWORD got = 0;
    size_t filled = 0;
    bool ok = false;

    if (url == NULL || body == NULL || cap == 0) {
        return false;
    }
    body[0] = '\0';
    ESP_LOGI(TAG, "GET %s", url);
    if (!split_https_url(url, host, sizeof(host), path, sizeof(path)) ||
            !to_wide(host, host_w, 128) || !to_wide(path, path_w, 384)) {
        ESP_LOGW(TAG, "bad url");
        return false;
    }
    session = WinHttpOpen(L"DeskDECK/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                          WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session == NULL) {
        ESP_LOGE(TAG, "WinHttpOpen failed");
        return false;
    }
    WinHttpSetTimeouts(session, WEATHER_HTTP_TIMEOUT_MS, WEATHER_HTTP_TIMEOUT_MS,
                       WEATHER_HTTP_TIMEOUT_MS, WEATHER_HTTP_TIMEOUT_MS);
    connect = WinHttpConnect(session, host_w, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (connect == NULL) {
        ESP_LOGW(TAG, "WinHttpConnect failed");
        WinHttpCloseHandle(session);
        return false;
    }
    request = WinHttpOpenRequest(connect, L"GET", path_w, NULL, WINHTTP_NO_REFERER,
                                 WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (request == NULL) {
        ESP_LOGW(TAG, "WinHttpOpenRequest failed");
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }
    if (!WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                            WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
            !WinHttpReceiveResponse(request, NULL)) {
        ESP_LOGW(TAG, "WinHttp request failed %lu", GetLastError());
        goto done;
    }
    if (!WinHttpQueryHeaders(request,
                             WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_size,
                             WINHTTP_NO_HEADER_INDEX)) {
        ESP_LOGW(TAG, "status query failed");
        goto done;
    }
    while (filled + 1 < cap &&
           WinHttpReadData(request, body + filled, (DWORD)(cap - 1 - filled), &got) &&
           got > 0) {
        filled += (size_t)got;
        body[filled] = '\0';
    }
    ESP_LOGI(TAG, "http %lu bytes=%u", (unsigned long)status, (unsigned)filled);
    if (status == 200 && filled > 0) {
        s_wifi_up = true;
        ok = true;
    }
done:
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return ok;
}

static void *weather_body_alloc(void)
{
    return malloc(WEATHER_BODY_MAX);
}

static void weather_body_free(void *p)
{
    free(p);
}

static int64_t weather_now_ms(void)
{
    return (int64_t)GetTickCount64();
}

static void weather_sleep_ms(unsigned ms)
{
    Sleep(ms);
}
#else
typedef struct {
    char *p;
    size_t cap;
    size_t len;
} weather_buf_t;

static esp_err_t on_http_data(esp_http_client_event_t *evt)
{
    weather_buf_t *buf = evt->user_data;

    if (evt->event_id != HTTP_EVENT_ON_DATA || buf == NULL || evt->data == NULL) {
        return ESP_OK;
    }
    if (buf->len + (size_t)evt->data_len + 1u > buf->cap) {
        return ESP_OK;
    }
    memcpy(buf->p + buf->len, evt->data, (size_t)evt->data_len);
    buf->len += (size_t)evt->data_len;
    buf->p[buf->len] = '\0';
    return ESP_OK;
}

static bool http_get(const char *url, char *body, size_t cap)
{
    weather_buf_t buf = { .p = body, .cap = cap, .len = 0 };
    esp_http_client_config_t config = {
        .url = url,
        .timeout_ms = WEATHER_HTTP_TIMEOUT_MS,
        .buffer_size = 2048,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .event_handler = on_http_data,
        .user_data = &buf,
    };
    esp_http_client_handle_t client;
    esp_err_t err;
    int status;

    if (url == NULL || body == NULL || cap == 0) {
        return false;
    }
    body[0] = '\0';
    ESP_LOGI(TAG, "GET %s", url);
    client = esp_http_client_init(&config);
    if (client == NULL) {
        ESP_LOGE(TAG, "http client init failed");
        return false;
    }
    err = esp_http_client_perform(client);
    status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "http fail %s", esp_err_to_name(err));
        return false;
    }
    ESP_LOGI(TAG, "http %d bytes=%u", status, (unsigned)buf.len);
    if (status == 200 && buf.len > 0) {
        s_wifi_up = true;
        return true;
    }
    return false;
}

static void *weather_body_alloc(void)
{
    void *p = heap_caps_malloc(WEATHER_BODY_MAX, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    if (p == NULL) {
        p = malloc(WEATHER_BODY_MAX);
    }
    return p;
}

static void weather_body_free(void *p)
{
    heap_caps_free(p);
}

static int64_t weather_now_ms(void)
{
    return (int64_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

static void weather_sleep_ms(unsigned ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}
#endif

static void run_geocode(void)
{
    char encoded[96];
    char url[192];
    char *body;
    char query[DECK_WEATHER_PLACE_LEN];

    hits_lock();
    memcpy(query, s_query, sizeof(query));
    hits_unlock();

    if (query[0] == '\0') {
        ESP_LOGW(TAG, "geocode skipped empty query");
        publish_hits(NULL, 0);
        return;
    }
    url_encode(encoded, sizeof(encoded), query);
    snprintf(url, sizeof(url),
             "https://geocoding-api.open-meteo.com/v1/search?name=%s&count=6&language=en&format=json",
             encoded);
    body = weather_body_alloc();
    if (body == NULL) {
        ESP_LOGE(TAG, "geocode body alloc failed");
        publish_hits(NULL, 0);
        return;
    }
    if (!http_get(url, body, WEATHER_BODY_MAX)) {
        weather_body_free(body);
        publish_hits(NULL, 0);
        return;
    }
    apply_geocode_json(body, query, false);
    weather_body_free(body);
}

static void run_forecast(void)
{
    deck_id_t id = deck_find(DECK_TYPE_WEATHER);
    deck_obj_t obj;
    char url[384];
    char *body;

    if (id == DECK_ID_NONE || !deck_get_obj(id, &obj)) {
        ESP_LOGW(TAG, "forecast skip: no weather object");
        return;
    }
    if (obj.attr.weather.place[0] == '\0') {
        ESP_LOGW(TAG, "forecast skip: no place");
        return;
    }
    if (weather_format_forecast_url(url, sizeof(url), obj.attr.weather.lat,
                                   obj.attr.weather.lon) <= 0) {
        ESP_LOGE(TAG, "forecast url failed");
        return;
    }
    body = weather_body_alloc();
    if (body == NULL) {
        ESP_LOGE(TAG, "forecast body alloc failed");
        return;
    }
    ESP_LOGI(TAG, "forecast %s", obj.attr.weather.place);
    if (http_get(url, body, WEATHER_BODY_MAX) && weather_apply_forecast_json(id, body)) {
        ESP_LOGI(TAG, "forecast live");
        s_last_forecast_ms = weather_now_ms();
    } else {
        ESP_LOGW(TAG, "forecast failed");
        s_last_forecast_ms = weather_now_ms();
    }
    weather_body_free(body);
}

static void weather_worker_loop(void)
{
    for (;;) {
        bool do_geo = false;
        bool do_fc = false;
        int64_t now = weather_now_ms();

        if (s_geo_pending) {
            s_geo_pending = false;
            do_geo = true;
        }
        if (weather_should_fetch_forecast(s_forecast_pending, s_wifi_up,
                                         s_last_forecast_ms, now)) {
            s_forecast_pending = false;
            do_fc = true;
        }
        if (do_geo) {
            run_geocode();
        }
        if (do_fc) {
            run_forecast();
        }
        weather_sleep_ms(200);
    }
}

#ifdef WEATHER_LIVE_HTTP
static DWORD WINAPI weather_worker(LPVOID arg)
{
    (void)arg;
    weather_worker_loop();
    return 0;
}

void weather_init(void)
{
    if (!s_cs_ready) {
        InitializeCriticalSection(&s_cs);
        s_cs_ready = true;
    }
    if (s_thread != NULL) {
        return;
    }
    s_thread = CreateThread(NULL, 0, weather_worker, NULL, 0, NULL);
    if (s_thread == NULL) {
        ESP_LOGE(TAG, "worker start failed");
    } else {
        ESP_LOGI(TAG, "PC weather worker started (live Open-Meteo)");
    }
}
#else
static void weather_worker(void *arg)
{
    (void)arg;
    weather_worker_loop();
}

void weather_init(void)
{
    if (s_lock == NULL) {
        s_lock = xSemaphoreCreateMutex();
    }
    if (s_task != NULL) {
        return;
    }
    if (xTaskCreate(weather_worker, "weather", 16384, NULL, 3, &s_task) != pdPASS) {
        ESP_LOGE(TAG, "worker start failed");
        s_task = NULL;
    } else {
        ESP_LOGI(TAG, "worker started");
    }
}
#endif
#endif
