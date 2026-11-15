#include "board/board.h"
#include "esp_log.h"
#include "bsp/esp32_s3_touch_lcd_4.h"
#include "nvs_flash.h"
#include "nvs.h"

#include <stdio.h>
#include <string.h>

static const char *TAG = "STORAGE";

#define SD_CFG_PATH   BSP_SD_MOUNT_POINT "/deskdeck.cfg"
#define SD_TMP_PATH   BSP_SD_MOUNT_POINT "/deskdeck.tmp"
#define NVS_NAMESPACE "deskdeck"
#define NVS_KEY_CFG   "cfg"

static board_storage_type_t s_backend = BOARD_STORAGE_NONE;

static bool probe_sdcard(void)
{
    esp_err_t err;
    esp_io_expander_handle_t expander = bsp_io_expander_init();

    // Rev4 routes SD DAT3/CS through CH32 EXIO4. Keep it high while CMD0
    // selects native SD mode; a low DAT3 selects SPI mode instead.
    if (expander == NULL) {
        ESP_LOGW(TAG, "SD DAT3 control unavailable");
        return false;
    }
    err = esp_io_expander_set_dir(expander, IO_EXPANDER_PIN_NUM_4, IO_EXPANDER_OUTPUT);
    if (err == ESP_OK) {
        err = esp_io_expander_set_level(expander, IO_EXPANDER_PIN_NUM_4, 1);
    }
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to release SD DAT3 (%s)", esp_err_to_name(err));
        return false;
    }

    ESP_LOGI(TAG, "Probing SD card storage at %s...", BSP_SD_MOUNT_POINT);
    err = bsp_sdcard_mount();
    if (err == ESP_OK) {
        s_backend = BOARD_STORAGE_SD;
        ESP_LOGI(TAG, "SD Card mounted successfully - using SD card as primary storage");
        return true;
    }

    ESP_LOGW(TAG, "SD Card mount failed (%s) - SD card absent or unformatted", esp_err_to_name(err));
    return false;
}

static bool init_nvs_fallback(void)
{
    esp_err_t err;

    ESP_LOGI(TAG, "Initializing internal NVS Flash fallback...");
    err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS partition truncated, erasing partition...");
        (void)nvs_flash_erase();
        err = nvs_flash_init();
    }
    if (err == ESP_OK) {
        s_backend = BOARD_STORAGE_NVS;
        ESP_LOGI(TAG, "NVS Flash ready - using NVS as active storage backend");
        return true;
    }

    ESP_LOGE(TAG, "NVS Flash init failed (%s)", esp_err_to_name(err));
    s_backend = BOARD_STORAGE_NONE;
    return false;
}

static const char *nvs_key_for_filename(const char *filename)
{
    if (filename != NULL && strstr(filename, "focus.bin") != NULL) {
        return "cfg_focus";
    }
    if (filename != NULL && strstr(filename, ".json") != NULL) {
        return "cfg_json";
    }
    return "cfg_bin";
}

static bool sd_read_file(const char *filename, void *buf, size_t max_len, size_t *out_len)
{
    char path[128];
    FILE *f;
    size_t n;

    if (filename == NULL || buf == NULL || max_len == 0) {
        return false;
    }
    snprintf(path, sizeof(path), "%s/%s", BSP_SD_MOUNT_POINT, filename);
    f = fopen(path, "rb");
    if (f == NULL) {
        ESP_LOGD(TAG, "SD: File '%s' not found", path);
        return false;
    }
    n = fread(buf, 1, max_len, f);
    fclose(f);
    if (out_len != NULL) {
        *out_len = n;
    }
    ESP_LOGD(TAG, "SD: Read %zu bytes from '%s'", n, path);
    return n > 0;
}

static bool sd_write_file(const char *filename, const void *buf, size_t len)
{
    char path[128];
    char tmp[128];
    FILE *f;
    size_t n;

    if (filename == NULL || buf == NULL || len == 0) {
        return false;
    }
    snprintf(path, sizeof(path), "%s/%s", BSP_SD_MOUNT_POINT, filename);
    snprintf(tmp, sizeof(tmp), "%s/%s.tmp", BSP_SD_MOUNT_POINT, filename);
    f = fopen(tmp, "wb");
    if (f == NULL) {
        ESP_LOGE(TAG, "SD: Failed to open '%s' for writing", tmp);
        return false;
    }
    n = fwrite(buf, 1, len, f);
    fflush(f);
    fclose(f);
    if (n != len) {
        ESP_LOGE(TAG, "SD: Short write (%zu / %zu bytes)", n, len);
        (void)remove(tmp);
        return false;
    }
    (void)remove(path);
    if (rename(tmp, path) != 0) {
        ESP_LOGE(TAG, "SD: Failed to rename temp file to '%s'", path);
        return false;
    }
    ESP_LOGD(TAG, "SD: Atomically wrote %zu bytes to '%s'", n, path);
    return true;
}

static bool nvs_read_file(const char *filename, void *buf, size_t max_len, size_t *out_len)
{
    const char *key = nvs_key_for_filename(filename);
    nvs_handle_t handle;
    esp_err_t err;
    size_t required = max_len;

    err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        return false;
    }
    err = nvs_get_blob(handle, key, buf, &required);
    nvs_close(handle);
    if (err != ESP_OK) {
        return false;
    }
    if (out_len != NULL) {
        *out_len = required;
    }
    ESP_LOGD(TAG, "NVS: Read %zu bytes blob from key '%s'", required, key);
    return true;
}

static bool nvs_write_file(const char *filename, const void *buf, size_t len)
{
    const char *key = nvs_key_for_filename(filename);
    nvs_handle_t handle;
    esp_err_t err;

    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS: Open namespace '%s' failed (%s)", NVS_NAMESPACE, esp_err_to_name(err));
        return false;
    }
    err = nvs_set_blob(handle, key, buf, len);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS: Write blob '%s' failed (%s)", key, esp_err_to_name(err));
        return false;
    }
    ESP_LOGD(TAG, "NVS: Saved and committed %zu bytes blob to key '%s'", len, key);
    return true;
}

bool board_storage_init(void)
{
    if (probe_sdcard()) {
        return true;
    }
    return init_nvs_fallback();
}

board_storage_type_t board_storage_get_type(void)
{
    return s_backend;
}

const char *board_storage_get_name(void)
{
    switch (s_backend) {
    case BOARD_STORAGE_SD:
        return "SD Card (FATFS)";
    case BOARD_STORAGE_NVS:
        return "Internal NVS Flash";
    case BOARD_STORAGE_HOST:
        return "Host File";
    default:
        return "None";
    }
}

bool board_storage_read_file(const char *filename, void *buf, size_t max_len, size_t *out_len)
{
    if (filename == NULL || buf == NULL || max_len == 0) {
        return false;
    }
    switch (s_backend) {
    case BOARD_STORAGE_SD:
        return sd_read_file(filename, buf, max_len, out_len);
    case BOARD_STORAGE_NVS:
        return nvs_read_file(filename, buf, max_len, out_len);
    default:
        return false;
    }
}

bool board_storage_write_file(const char *filename, const void *buf, size_t len)
{
    if (filename == NULL || buf == NULL || len == 0) {
        return false;
    }
    switch (s_backend) {
    case BOARD_STORAGE_SD:
        return sd_write_file(filename, buf, len);
    case BOARD_STORAGE_NVS:
        return nvs_write_file(filename, buf, len);
    default:
        return false;
    }
}

bool board_storage_read(void *buf, size_t len)
{
    size_t actual = 0;
    return board_storage_read_file("deskdeck.cfg", buf, len, &actual) && (actual == len);
}

bool board_storage_write(const void *buf, size_t len)
{
    return board_storage_write_file("deskdeck.cfg", buf, len);
}
