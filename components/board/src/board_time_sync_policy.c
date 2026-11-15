#include "board_time_sync_policy.h"

#include <stddef.h>

bool board_time_sync_policy_connected(board_time_sync_policy_t *policy,
                                      const board_time_sync_ops_t *ops)
{
    if (policy == NULL || ops == NULL || ops->init == NULL || ops->start == NULL) {
        return false;
    }
    if (policy->connected) {
        return true;
    }
    if (!policy->initialized) {
        if (!ops->init(ops->ctx)) {
            return false;
        }
        policy->initialized = true;
    }
    if (!ops->start(ops->ctx)) {
        return false;
    }
    policy->connected = true;
    return true;
}

void board_time_sync_policy_disconnected(board_time_sync_policy_t *policy)
{
    if (policy != NULL) {
        policy->connected = false;
    }
}

bool board_time_sync_policy_synced(board_time_sync_policy_t *policy, time_t now,
                                   const board_time_sync_ops_t *ops)
{
    if (policy == NULL || ops == NULL || ops->store_rtc == NULL || now < 1577836800) {
        return false;
    }
    if (policy->last_rtc_write == now) {
        return true;
    }
    if (!ops->store_rtc(now, ops->ctx)) {
        return false;
    }
    policy->last_rtc_write = now;
    return true;
}
