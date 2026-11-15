#include "board_time_sync.h"
#include "board_time_sync_policy.h"
#include "board/board.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif_sntp.h"

#include <time.h>

static const char *TAG = "board.time";
static board_time_sync_policy_t s_policy;

static bool store_rtc(time_t now, void *ctx)
{
    (void)ctx;
    return board_rtc_set(now);
}

static void on_time_sync(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    const esp_netif_sntp_time_sync_t *sync = data;
    board_time_sync_ops_t ops = { .store_rtc = store_rtc };
    time_t now;

    (void)arg;
    (void)base;
    (void)id;
    if (sync == NULL) {
        return;
    }
    now = sync->tv.tv_sec;
    if (board_time_sync_policy_synced(&s_policy, now, &ops)) {
        ESP_LOGI(TAG, "Network time synced; RTC updated (%lld UTC)", (long long)now);
    } else {
        ESP_LOGW(TAG, "Network time received but RTC update failed (%lld UTC)", (long long)now);
    }
}

static bool init_sntp(void *ctx)
{
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    esp_err_t err;

    (void)ctx;
    config.start = false;
    config.wait_for_sync = false;
    err = esp_event_handler_register(NETIF_SNTP_EVENT, NETIF_SNTP_TIME_SYNC,
                                     on_time_sync, NULL);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "SNTP event registration failed: %s", esp_err_to_name(err));
        return false;
    }
    err = esp_netif_sntp_init(&config);
    if (err != ESP_OK) {
        (void)esp_event_handler_unregister(NETIF_SNTP_EVENT, NETIF_SNTP_TIME_SYNC,
                                           on_time_sync);
        ESP_LOGW(TAG, "SNTP initialization failed: %s", esp_err_to_name(err));
        return false;
    }
    return true;
}

static bool start_sntp(void *ctx)
{
    esp_err_t err;
    (void)ctx;
    err = esp_netif_sntp_start();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "SNTP start failed: %s", esp_err_to_name(err));
        return false;
    }
    return true;
}

bool board_time_sync_start(void)
{
    board_time_sync_ops_t ops = {
        .init = init_sntp,
        .start = start_sntp,
    };
    return board_time_sync_policy_connected(&s_policy, &ops);
}

void board_time_sync_disconnected(void)
{
    board_time_sync_policy_disconnected(&s_policy);
}
