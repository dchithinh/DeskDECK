#include "deck_sync.h"
#include "deck_storage_json.h"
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
    case DECK_ACT_SET_BACKLIGHT:
    case DECK_ACT_SET_SLEEP:
    case DECK_ACT_TOGGLE_NIGHT_DIM:
    case DECK_ACT_CONNECT_WIFI:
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
    out->night_dim = s->sleep.night_dim;
    safe_copy_str(out->wifi_ssid, sizeof(out->wifi_ssid), s->wifi.ssid);
    out->wifi_autoconnect = true;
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
        ESP_LOGI(TAG, "Persisted settings + %u objects saved in JSON (%zu bytes to %s)",
                 count, n, fn);
    } else {
        ESP_LOGE(TAG, "Failed to write JSON storage to '%s'", fn);
    }
    free(buffer);
    return ok;
}

static bool commit_snapshot(void)
{
    deck_id_t sid;
    deck_obj_t sobj;
    hw_persisted_settings_t cfg;

    sid = deck_find(DECK_TYPE_SETTINGS);
    if (sid == DECK_ID_NONE || !deck_get_obj(sid, &sobj)) {
        ESP_LOGW(TAG, "Cannot commit: settings object not found");
        return false;
    }

    pack_persisted_cfg(&sobj.attr.settings, &cfg);
#if DECK_STORAGE_FORMAT_JSON
    return commit_snapshot_json(&cfg);
#else
    bool ok = hw_storage_save_settings(&cfg);
    if (ok) {
        ESP_LOGI(TAG, "Persisted settings saved (BL=%u%%, Sleep=%um, NightDim=%d, WiFi='%s')",
                 cfg.backlight_pct, cfg.sleep_minutes, cfg.night_dim, cfg.wifi_ssid);
    } else {
        ESP_LOGE(TAG, "Failed to save persisted settings to storage");
    }
    return ok;
#endif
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
    out_settings->sleep.night_dim = cfg->night_dim;
    if (cfg->wifi_ssid[0] != '\0') {
        safe_copy_str(out_settings->wifi.ssid, sizeof(out_settings->wifi.ssid), cfg->wifi_ssid);
    }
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
    out_settings->sleep.night_dim = cfg.night_dim;
    if (cfg.wifi_ssid[0] != '\0') {
        safe_copy_str(out_settings->wifi.ssid, sizeof(out_settings->wifi.ssid), cfg.wifi_ssid);
    }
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
            ESP_LOGI(TAG, "Loaded settings + %u objects from JSON (%s)",
                     obj_count, hw_storage_get_filename(".json"));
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

    ret = xTaskCreatePinnedToCore(sync_worker_task, "deck_sync", 3072, NULL, 1, &s_sync_task, 0);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create deck_sync task");
        return false;
    }
    return true;
#endif
}
