#include "deck_sync.h"
#include "deck_storage_json.h"
#include "deck_focus.h"
#include "esp_log.h"

#include <stdlib.h>
#include <string.h>

#ifdef UI_SIM
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#endif

static const char *TAG = "DECK_SYNC";

/* The object array and JSON buffer together exceed the sync task's stack. */
typedef struct {
    deck_obj_t objs[DECK_OBJ_MAX];
    char json[DECK_STORAGE_JSON_BUF_MAX];
} deck_sync_buffer_t;

#ifdef UI_SIM
static HANDLE s_sync_event;
static HANDLE s_sync_thread;
#else
static TaskHandle_t s_sync_task;
#endif

bool deck_sync_is_persisted_act(deck_act_t act)
{
    switch (act) {
    case DECK_ACT_SET_MINUTES:
    case DECK_ACT_FOCUS_SET_DURATION:
    case DECK_ACT_FOCUS_SET_DAILY_GOAL:
    case DECK_ACT_FOCUS_SET_AUTO_BREAK:
    case DECK_ACT_SET_BACKLIGHT:
    case DECK_ACT_SET_SLEEP:
    case DECK_ACT_SET_IDLE:
    case DECK_ACT_TOGGLE_NIGHT_DIM:
    case DECK_ACT_FORGET_WIFI:
#if DECK_STORAGE_FORMAT_JSON
    case DECK_ACT_TOGGLE_ON:
    case DECK_ACT_SET_ON:
    case DECK_ACT_SET_BRIGHTNESS:
    case DECK_ACT_SET_SPEED:
    case DECK_ACT_SET_WING:
    case DECK_ACT_SET_TARGET:
#endif
        return true;
    default:
        return false;
    }
}

#if !DECK_STORAGE_FORMAT_JSON
typedef struct {
    uint32_t magic;
    uint16_t version;
    deck_focus_settings_t settings;
    deck_focus_history_t history;
    uint32_t checksum;
} focus_blob_t;

static uint32_t focus_checksum(const focus_blob_t *blob)
{
    const uint8_t *p = (const uint8_t *)blob;
    size_t i;
    uint32_t h = 2166136261u;
    for (i = 0; i < offsetof(focus_blob_t, checksum); i++) h = (h ^ p[i]) * 16777619u;
    return h;
}

static bool save_focus_binary(void)
{
    deck_id_t id = deck_find(DECK_TYPE_FOCUS);
    deck_obj_t obj;
    focus_blob_t blob = {0};
    if (id == DECK_ID_NONE || !deck_get_obj(id, &obj)) return true;
    blob.magic = 0x464F4353u;
    blob.version = 1;
    blob.settings = obj.attr.focus.settings;
    blob.history = obj.attr.focus.history;
    blob.checksum = focus_checksum(&blob);
    return hw_storage_write_raw("focus.bin", &blob, sizeof(blob));
}

static bool load_focus_binary(void)
{
    focus_blob_t blob;
    deck_obj_t obj = {0};
    size_t len = 0;
    if (!hw_storage_read_raw("focus.bin", &blob, sizeof(blob), &len) || len != sizeof(blob) ||
        blob.magic != 0x464F4353u || blob.version != 1 || blob.checksum != focus_checksum(&blob))
        return false;
    if (!deck_focus_work_min_ok(blob.settings.work_min) ||
        blob.settings.daily_goal_min < 30 || blob.settings.daily_goal_min > 480 ||
        blob.settings.daily_goal_min % 30 || blob.history.cycle_position > 3 ||
        blob.history.recent_count > DECK_FOCUS_RECENTS) return false;
    obj.id = 2;
    obj.type = DECK_TYPE_FOCUS;
    memcpy(obj.name, "Focus", 6);
    deck_focus_defaults(&obj.attr.focus);
    obj.attr.focus.settings = blob.settings;
    obj.attr.focus.history = blob.history;
    if (!deck_focus_history_valid(&obj.attr.focus.history))
        memset(&obj.attr.focus.history, 0, sizeof(obj.attr.focus.history));
    deck_focus_reset_runtime(&obj.attr.focus);
    deck_restore_objects(&obj, 1);
    return true;
}
#endif

static void safe_copy_str(char *dst, size_t dst_cap, const char *src)
{
    size_t i = 0;

    if (dst == NULL || dst_cap == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    while (i + 1 < dst_cap && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void pack_persisted_cfg(const deck_settings_attr_t *s, hw_persisted_settings_t *out)
{
    memset(out, 0, sizeof(*out));
    out->magic = HW_STORAGE_MAGIC;
    out->version = HW_STORAGE_VERSION;
    out->backlight_pct = s->display.backlight_pct;
    out->sleep_minutes = s->sleep.min;
    out->idle_minutes = s->idle.min;
    out->night_dim = s->sleep.night_dim;
    safe_copy_str(out->wifi_ssid, sizeof(out->wifi_ssid), s->wifi.ssid);
    out->wifi_autoconnect = true;
    out->wifi_saved_count = s->wifi.saved_count;
    if (out->wifi_saved_count > HW_WIFI_SAVED_MAX) {
        out->wifi_saved_count = HW_WIFI_SAVED_MAX;
    }
    {
        uint8_t i;
        for (i = 0; i < out->wifi_saved_count; i++) {
            safe_copy_str(out->wifi_saved[i].ssid, sizeof(out->wifi_saved[i].ssid),
                          s->wifi.saved[i].ssid);
            safe_copy_str(out->wifi_saved[i].pass, sizeof(out->wifi_saved[i].pass),
                          s->wifi.saved[i].pass);
        }
    }
    safe_copy_str(out->wifi_last_ssid, sizeof(out->wifi_last_ssid), s->wifi.last_ssid);
}

static bool commit_snapshot_json(const hw_persisted_settings_t *cfg)
{
    deck_sync_buffer_t *buffer = malloc(sizeof(*buffer));
    uint8_t count;
    size_t n;
    const char *fn;
    bool ok;

    if (buffer == NULL) {
        ESP_LOGE(TAG, "Failed to allocate JSON snapshot buffer");
        return false;
    }
    count = deck_get_all(buffer->objs, DECK_OBJ_MAX);
    n = deck_storage_to_json(cfg, buffer->objs, count,
                             buffer->json, sizeof(buffer->json));
    if (n == 0) {
        ESP_LOGE(TAG, "Failed to serialize JSON snapshot");
        free(buffer);
        return false;
    }
    fn = hw_storage_get_filename(".json");
    ok = hw_storage_write_raw(fn, buffer->json, n);
    if (ok) {
        uint8_t i;
        uint32_t week = 0;
        uint16_t minutes = 0;

        for (i = 0; i < count; i++) {
            if (buffer->objs[i].type == DECK_TYPE_FOCUS) {
                uint8_t d;
                week = buffer->objs[i].attr.focus.history.week_key;
                for (d = 0; d < DECK_FOCUS_WEEK_DAYS; d++) {
                    minutes = (uint16_t)(minutes +
                                         buffer->objs[i].attr.focus.history.days[d].minutes);
                }
                break;
            }
        }
        ESP_LOGI(TAG,
                 "Persisted settings + %u objects saved in JSON (%zu bytes to %s, focus week=%lu min=%u)",
                 count, n, fn, (unsigned long)week, (unsigned)minutes);
    } else {
        ESP_LOGE(TAG, "Failed to write JSON storage to '%s'", fn);
    }
    free(buffer);
    return ok;
}

static bool commit_snapshot(void)
{
    deck_id_t sid;
    deck_obj_t *sobj;
    hw_persisted_settings_t *cfg;
    bool ok;

    sid = deck_find(DECK_TYPE_SETTINGS);
    if (sid == DECK_ID_NONE) {
        ESP_LOGW(TAG, "Cannot commit: settings object not found");
        return false;
    }
    sobj = malloc(sizeof(*sobj));
    cfg = malloc(sizeof(*cfg));
    if (sobj == NULL || cfg == NULL) {
        ESP_LOGE(TAG, "Failed to allocate snapshot state");
        free(sobj);
        free(cfg);
        return false;
    }
    if (!deck_get_obj(sid, sobj)) {
        ESP_LOGW(TAG, "Cannot commit: settings object not found");
        free(sobj);
        free(cfg);
        return false;
    }

    pack_persisted_cfg(&sobj->attr.settings, cfg);
#if DECK_STORAGE_FORMAT_JSON
    ok = commit_snapshot_json(cfg);
#else
    ok = hw_storage_save_settings(cfg);
    if (ok) {
        ok = save_focus_binary();
    }
    if (ok) {
        ESP_LOGI(TAG, "Persisted settings saved (BL=%u%%, Sleep=%um, NightDim=%d, WiFi='%s')",
                 cfg->backlight_pct, cfg->sleep_minutes, cfg->night_dim, cfg->wifi_ssid);
    } else {
        ESP_LOGE(TAG, "Failed to save persisted settings to storage");
    }
#endif
    free(sobj);
    free(cfg);
    return ok;
}

#ifdef UI_SIM
static void wait_for_notify_sim(void)
{
    (void)WaitForSingleObject(s_sync_event, INFINITE);
}

static void debounce_settle_sim(void)
{
    while (WaitForSingleObject(s_sync_event, DECK_SYNC_DEBOUNCE_MS) == WAIT_OBJECT_0) {
        ESP_LOGD(TAG, "Write debouncing extended by %d ms", DECK_SYNC_DEBOUNCE_MS);
    }
}

static DWORD WINAPI sync_worker_thread(LPVOID arg)
{
    (void)arg;
    ESP_LOGI(TAG, "Simulator sync thread started");
    while (1) {
        wait_for_notify_sim();
        debounce_settle_sim();
        (void)commit_snapshot();
    }
    return 0;
}
#else
static void wait_for_notify_rtos(void)
{
    (void)ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
}

static void debounce_settle_rtos(void)
{
    while (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(DECK_SYNC_DEBOUNCE_MS)) > 0) {
        ESP_LOGD(TAG, "Write debouncing extended by %d ms", DECK_SYNC_DEBOUNCE_MS);
    }
}

static void sync_worker_task(void *arg)
{
    (void)arg;
    ESP_LOGI(TAG, "FreeRTOS sync task started on Core 0");
    while (1) {
        wait_for_notify_rtos();
        debounce_settle_rtos();
        (void)commit_snapshot();
    }
}
#endif

static void apply_restored_settings(const hw_persisted_settings_t *cfg,
                                    deck_settings_attr_t *out_settings)
{
    if (cfg->backlight_pct >= 10 && cfg->backlight_pct <= 100) {
        out_settings->display.backlight_pct = cfg->backlight_pct;
    }
    out_settings->sleep.min = cfg->sleep_minutes;
    out_settings->idle.min = cfg->idle_minutes;
    out_settings->sleep.night_dim = cfg->night_dim;
    if (cfg->wifi_ssid[0] != '\0') {
        safe_copy_str(out_settings->wifi.ssid, sizeof(out_settings->wifi.ssid), cfg->wifi_ssid);
    }
    out_settings->wifi.saved_count = cfg->wifi_saved_count;
    if (out_settings->wifi.saved_count > DECK_WIFI_SAVED_MAX) {
        out_settings->wifi.saved_count = DECK_WIFI_SAVED_MAX;
    }
    {
        uint8_t i;
        for (i = 0; i < out_settings->wifi.saved_count; i++) {
            safe_copy_str(out_settings->wifi.saved[i].ssid,
                          sizeof(out_settings->wifi.saved[i].ssid),
                          cfg->wifi_saved[i].ssid);
            safe_copy_str(out_settings->wifi.saved[i].pass,
                          sizeof(out_settings->wifi.saved[i].pass),
                          cfg->wifi_saved[i].pass);
        }
    }
    safe_copy_str(out_settings->wifi.last_ssid, sizeof(out_settings->wifi.last_ssid),
                  cfg->wifi_last_ssid);
}

static bool load_initial_json(hw_persisted_settings_t *cfg,
                              deck_sync_buffer_t *buffer,
                              uint8_t *obj_count)
{
    size_t len = 0;
    const char *fn = hw_storage_get_filename(".json");

    if (!hw_storage_read_raw(fn, buffer->json, sizeof(buffer->json) - 1, &len) || len == 0) {
        return false;
    }
    buffer->json[len] = '\0';
    return deck_storage_from_json(buffer->json, cfg, buffer->objs,
                                  DECK_OBJ_MAX, obj_count);
}

static bool orig_load_initial(deck_settings_attr_t *out_settings)
{
    hw_persisted_settings_t cfg;

#if !DECK_STORAGE_FORMAT_JSON
    (void)load_focus_binary();
#endif

    if (out_settings == NULL) {
        return false;
    }
    if (!hw_storage_load_settings(&cfg)) {
        ESP_LOGW(TAG, "No valid settings on storage (defaults will be applied)");
        return false;
    }

    ESP_LOGI(TAG, "Restored settings from %s (BL=%u%%, Sleep=%um, NightDim=%d, WiFi='%s')",
             hw_storage_get_backend_name(),
             cfg.backlight_pct, cfg.sleep_minutes, cfg.night_dim, cfg.wifi_ssid);

    if (cfg.backlight_pct >= 10 && cfg.backlight_pct <= 100) {
        out_settings->display.backlight_pct = cfg.backlight_pct;
    }
    out_settings->sleep.min = cfg.sleep_minutes;
    out_settings->idle.min = cfg.idle_minutes;
    out_settings->sleep.night_dim = cfg.night_dim;
    if (cfg.wifi_ssid[0] != '\0') {
        safe_copy_str(out_settings->wifi.ssid, sizeof(out_settings->wifi.ssid), cfg.wifi_ssid);
    }
    apply_restored_settings(&cfg, out_settings);
    return true;
}

bool deck_sync_load_initial(deck_settings_attr_t *out_settings)
{
    if (out_settings == NULL) {
        return false;
    }
#if DECK_STORAGE_FORMAT_JSON
    deck_sync_buffer_t *buffer = malloc(sizeof(*buffer));
    if (buffer != NULL) {
        hw_persisted_settings_t cfg;
        uint8_t obj_count = 0;
        bool loaded = load_initial_json(&cfg, buffer, &obj_count);
        if (loaded) {
            uint8_t i;
            uint32_t week = 0;
            uint16_t minutes = 0;

            for (i = 0; i < obj_count; i++) {
                if (buffer->objs[i].type == DECK_TYPE_FOCUS) {
                    uint8_t d;
                    week = buffer->objs[i].attr.focus.history.week_key;
                    for (d = 0; d < DECK_FOCUS_WEEK_DAYS; d++) {
                        minutes = (uint16_t)(minutes +
                                             buffer->objs[i].attr.focus.history.days[d].minutes);
                    }
                    break;
                }
            }
            ESP_LOGI(TAG,
                     "Loaded settings + %u objects from JSON (%s, focus week=%lu min=%u)",
                     obj_count, hw_storage_get_filename(".json"),
                     (unsigned long)week, (unsigned)minutes);
            apply_restored_settings(&cfg, out_settings);
            if (obj_count > 0) {
                deck_restore_objects(buffer->objs, obj_count);
            }
        }
        free(buffer);
        if (loaded) {
            return true;
        }
    } else {
        ESP_LOGE(TAG, "Failed to allocate JSON restore buffer");
    }
#endif
    return orig_load_initial(out_settings);
}

void deck_sync_notify(void)
{
#ifdef UI_SIM
    if (s_sync_event != NULL) {
        SetEvent(s_sync_event);
    }
#else
    if (s_sync_task != NULL) {
        xTaskNotifyGive(s_sync_task);
    }
#endif
}

bool deck_sync_init(void)
{
#ifdef UI_SIM
    s_sync_event = CreateEvent(NULL, FALSE, FALSE, NULL);
    if (s_sync_event == NULL) {
        ESP_LOGE(TAG, "Failed to create sync event");
        return false;
    }
    s_sync_thread = CreateThread(NULL, 0, sync_worker_thread, NULL, 0, NULL);
    if (s_sync_thread == NULL) {
        ESP_LOGE(TAG, "Failed to create sync thread");
        return false;
    }
    return true;
#else
    BaseType_t ret;

    ret = xTaskCreatePinnedToCore(sync_worker_task, "deck_sync", 4096, NULL, 1, &s_sync_task, 0);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create deck_sync task");
        return false;
    }
    return true;
#endif
}
