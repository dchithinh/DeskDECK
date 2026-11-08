#include "board/board.h"
#include "board_priv.h"

#include "esp_log.h"

#include <stdint.h>
#include <string.h>

static const char *TAG = "board.rtc";
static i2c_master_dev_handle_t s_rtc;

static uint8_t bcd2bin(uint8_t v)
{
    return (uint8_t)((v >> 4) * 10 + (v & 0x0F));
}

static uint8_t bin2bcd(uint8_t v)
{
    return (uint8_t)(((v / 10) << 4) | (v % 10));
}

static time_t utc_from_tm(const struct tm *t)
{
    int y = t->tm_year + 1900;
    int m = t->tm_mon + 1;
    int d = t->tm_mday;
    int64_t days;

    if (m < 3) {
        y--;
        m += 12;
    }
    days = 365LL * y + y / 4 - y / 100 + y / 400 + (153LL * m - 457) / 5 + d - 719163;
    return (time_t)(days * 86400LL + t->tm_hour * 3600 + t->tm_min * 60 + t->tm_sec);
}

static bool rtc_write(uint8_t reg, const uint8_t *data, size_t n)
{
    uint8_t buf[8];
    if (s_rtc == NULL || data == NULL || n + 1 > sizeof(buf)) {
        return false;
    }
    buf[0] = reg;
    memcpy(buf + 1, data, n);
    return i2c_master_transmit(s_rtc, buf, n + 1, 50) == ESP_OK;
}

static bool rtc_read(uint8_t reg, uint8_t *data, size_t n)
{
    if (s_rtc == NULL || data == NULL) {
        return false;
    }
    return i2c_master_transmit_receive(s_rtc, &reg, 1, data, n, 50) == ESP_OK;
}

bool board_rtc_init(void)
{
    i2c_master_bus_handle_t bus;
    i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BOARD_RTC_ADDR,
        .scl_speed_hz = 100000,
    };
    uint8_t ctrl = 0x00;

    if (s_rtc != NULL) {
        return true;
    }
    bus = board_i2c_bus();
    if (bus == NULL) {
        ESP_LOGW(TAG, "I2C bus not ready for RTC");
        return false;
    }
    if (i2c_master_probe(bus, BOARD_RTC_ADDR, 50) != ESP_OK) {
        ESP_LOGW(TAG, "PCF85063 not found at 0x%02X", BOARD_RTC_ADDR);
        return false;
    }
    if (i2c_master_bus_add_device(bus, &cfg, &s_rtc) != ESP_OK) {
        s_rtc = NULL;
        return false;
    }
    if (!rtc_write(0x00, &ctrl, 1)) {
        ESP_LOGW(TAG, "PCF85063 Control_1 write failed");
        return false;
    }
    ESP_LOGI(TAG, "PCF85063 ready");
    return true;
}

bool board_rtc_get(time_t *out)
{
    uint8_t raw[7];
    struct tm tmv;

    if (out == NULL || s_rtc == NULL) {
        return false;
    }
    if (!rtc_read(0x04, raw, sizeof(raw))) {
        return false;
    }
    if ((raw[0] & 0x80) != 0) {
        return false;
    }
    memset(&tmv, 0, sizeof(tmv));
    tmv.tm_sec = bcd2bin(raw[0] & 0x7F);
    tmv.tm_min = bcd2bin(raw[1] & 0x7F);
    tmv.tm_hour = bcd2bin(raw[2] & 0x3F);
    tmv.tm_mday = bcd2bin(raw[3] & 0x3F);
    tmv.tm_wday = bcd2bin(raw[4] & 0x07);
    tmv.tm_mon = bcd2bin(raw[5] & 0x1F) - 1;
    tmv.tm_year = bcd2bin(raw[6]) + 100;
    tmv.tm_isdst = 0;
    *out = utc_from_tm(&tmv);
    return *out > 0;
}

bool board_rtc_set(time_t now)
{
    uint8_t raw[7];
    struct tm tmv;

    if (s_rtc == NULL || now <= 0) {
        return false;
    }
    if (gmtime_r(&now, &tmv) == NULL) {
        return false;
    }
    raw[0] = bin2bcd((uint8_t)tmv.tm_sec);
    raw[1] = bin2bcd((uint8_t)tmv.tm_min);
    raw[2] = bin2bcd((uint8_t)tmv.tm_hour);
    raw[3] = bin2bcd((uint8_t)tmv.tm_mday);
    raw[4] = bin2bcd((uint8_t)tmv.tm_wday);
    raw[5] = bin2bcd((uint8_t)(tmv.tm_mon + 1));
    raw[6] = bin2bcd((uint8_t)(tmv.tm_year % 100));
    return rtc_write(0x04, raw, sizeof(raw));
}
