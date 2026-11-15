#ifndef BOARD_TIME_SYNC_POLICY_H
#define BOARD_TIME_SYNC_POLICY_H

#include <stdbool.h>
#include <time.h>

typedef struct {
    bool initialized;
    bool connected;
    time_t last_rtc_write;
} board_time_sync_policy_t;

typedef struct {
    bool (*init)(void *ctx);
    bool (*start)(void *ctx);
    bool (*store_rtc)(time_t now, void *ctx);
    void *ctx;
} board_time_sync_ops_t;

bool board_time_sync_policy_connected(board_time_sync_policy_t *policy,
                                      const board_time_sync_ops_t *ops);
void board_time_sync_policy_disconnected(board_time_sync_policy_t *policy);
bool board_time_sync_policy_synced(board_time_sync_policy_t *policy, time_t now,
                                   const board_time_sync_ops_t *ops);

#endif
