#include "board_time_sync_policy.h"

#include <assert.h>
#include <stdio.h>

typedef struct {
    int init_count;
    int start_count;
    int rtc_count;
    bool rtc_ok;
} fake_t;

static bool init_sntp(void *ctx)
{
    ((fake_t *)ctx)->init_count++;
    return true;
}
static bool start_sntp(void *ctx)
{
    ((fake_t *)ctx)->start_count++;
    return true;
}
static bool store_rtc(time_t now, void *ctx)
{
    fake_t *fake = ctx;
    assert(now == 1794700000 || now == 1794700001);
    fake->rtc_count++;
    return fake->rtc_ok;
}

int main(void)
{
    fake_t fake = { .rtc_ok = true };
    board_time_sync_policy_t policy = {0};
    board_time_sync_ops_t ops = {
        .init = init_sntp,
        .start = start_sntp,
        .store_rtc = store_rtc,
        .ctx = &fake,
    };

    assert(board_time_sync_policy_connected(&policy, &ops));
    assert(fake.init_count == 1 && fake.start_count == 1);
    assert(board_time_sync_policy_connected(&policy, &ops));
    assert(fake.init_count == 1 && fake.start_count == 1);
    board_time_sync_policy_disconnected(&policy);
    assert(board_time_sync_policy_connected(&policy, &ops));
    assert(fake.init_count == 1 && fake.start_count == 2);

    assert(!board_time_sync_policy_synced(&policy, 1000, &ops));
    assert(fake.rtc_count == 0);
    assert(board_time_sync_policy_synced(&policy, 1794700000, &ops));
    assert(fake.rtc_count == 1);
    assert(board_time_sync_policy_synced(&policy, 1794700000, &ops));
    assert(fake.rtc_count == 1);
    fake.rtc_ok = false;
    assert(!board_time_sync_policy_synced(&policy, 1794700001, &ops));
    assert(fake.rtc_count == 2);
    fake.rtc_ok = true;
    assert(board_time_sync_policy_synced(&policy, 1794700001, &ops));
    assert(fake.rtc_count == 3);
    puts("Time sync policy passed");
    return 0;
}
