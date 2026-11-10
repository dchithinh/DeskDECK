#include "deck/deck_hub.h"
#include "esp_log.h"

#include <stdio.h>
#include <string.h>

#ifdef UI_SIM
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#endif

static const char *TAG = "HUB";

/* --- Mock Transport Default Implementation --- */

static bool mock_init(void)
{
    ESP_LOGI(TAG, "[Mock Transport] Initialized");
    return true;
}

static bool mock_connect(const char *uri)
{
    ESP_LOGI(TAG, "[Mock Transport] Connected to %s", uri ? uri : "mqtt://localhost:1883");
    return true;
}

static bool mock_publish(const char *topic, const char *payload, int qos)
{
    (void)qos;
    ESP_LOGI(TAG, "[Mock Transport] PUB '%s' -> %s", topic, payload);
    return true;
}

static bool mock_disconnect(void)
{
    ESP_LOGI(TAG, "[Mock Transport] Disconnected");
    return true;
}

static hub_status_t mock_status(void)
{
    return HUB_STATUS_CONNECTED;
}

static const hub_transport_t s_mock_transport = {
    .name = "Mock / Loopback Transport",
    .init = mock_init,
    .connect = mock_connect,
    .publish = mock_publish,
    .disconnect = mock_disconnect,
    .status = mock_status,
};

static const hub_transport_t *s_active_transport = &s_mock_transport;

/* --- Action Serializers (Small Helpers) --- */

static void fmt_light_payload(char *buf, size_t cap, deck_act_t act, const deck_act_arg_t *arg)
{
    if (act == DECK_ACT_SET_ON) {
        snprintf(buf, cap, "{\"state\":\"%s\"}", arg->b ? "ON" : "OFF");
    } else if (act == DECK_ACT_TOGGLE_ON) {
        snprintf(buf, cap, "{\"state\":\"TOGGLE\"}");
    } else if (act == DECK_ACT_SET_BRIGHTNESS) {
        snprintf(buf, cap, "{\"brightness\":%u}", (unsigned)arg->u8);
    } else {
        snprintf(buf, cap, "{}");
    }
}

static void fmt_fan_payload(char *buf, size_t cap, deck_act_t act, const deck_act_arg_t *arg)
{
    if (act == DECK_ACT_SET_ON) {
        snprintf(buf, cap, "{\"state\":\"%s\"}", arg->b ? "ON" : "OFF");
    } else if (act == DECK_ACT_SET_SPEED) {
        snprintf(buf, cap, "{\"speed\":%u}", (unsigned)arg->u8);
    } else if (act == DECK_ACT_SET_WING) {
        snprintf(buf, cap, "{\"wing\":%u}", (unsigned)arg->u8);
    } else {
        snprintf(buf, cap, "{\"state\":\"TOGGLE\"}");
    }
}

static void fmt_climate_payload(char *buf, size_t cap, deck_act_t act, const deck_act_arg_t *arg)
{
    if (act == DECK_ACT_SET_TARGET || act == DECK_ACT_NUDGE_TARGET) {
        snprintf(buf, cap, "{\"target_temp\":%d}", arg->i);
    } else {
        snprintf(buf, cap, "{}");
    }
}

static void fmt_player_payload(char *buf, size_t cap, deck_act_t act, const deck_act_arg_t *arg)
{
    (void)arg;
    if (act == DECK_ACT_TOGGLE_PLAY) {
        snprintf(buf, cap, "{\"action\":\"toggle_play\"}");
    } else {
        snprintf(buf, cap, "{\"action\":\"skip\"}");
    }
}

static void fmt_focus_payload(char *buf, size_t cap, deck_act_t act, const deck_act_arg_t *arg)
{
    if (act == DECK_ACT_SET_MINUTES) {
        snprintf(buf, cap, "{\"focus_minutes\":%u}", (unsigned)arg->u16);
    } else if (act == DECK_ACT_TOGGLE_RUN) {
        snprintf(buf, cap, "{\"action\":\"toggle_run\"}");
    } else if (act == DECK_ACT_PAUSE) {
        snprintf(buf, cap, "{\"action\":\"pause\"}");
    } else if (act == DECK_ACT_RESET) {
        snprintf(buf, cap, "{\"action\":\"reset\"}");
    } else {
        snprintf(buf, cap, "{\"action\":\"skip_session\"}");
    }
}

static void format_job_payload(char *buf, size_t cap, const hub_job_t *job)
{
    switch (job->obj_type) {
    case DECK_TYPE_LIGHT:
        fmt_light_payload(buf, cap, job->act, &job->arg);
        break;
    case DECK_TYPE_FAN:
        fmt_fan_payload(buf, cap, job->act, &job->arg);
        break;
    case DECK_TYPE_CLIMATE:
        fmt_climate_payload(buf, cap, job->act, &job->arg);
        break;
    case DECK_TYPE_PLAYER:
        fmt_player_payload(buf, cap, job->act, &job->arg);
        break;
    case DECK_TYPE_FOCUS:
        fmt_focus_payload(buf, cap, job->act, &job->arg);
        break;
    default:
        snprintf(buf, cap, "{\"act\":%d}", (int)job->act);
        break;
    }
}

static void format_job_topic(char *buf, size_t cap, const hub_job_t *job)
{
    snprintf(buf, cap, "deskdeck/%u/set", (unsigned)job->obj_id);
}

static void dispatch_job(const hub_job_t *job)
{
    char topic[HUB_TOPIC_MAX_LEN];
    char payload[HUB_PAYLOAD_MAX_LEN];

    format_job_topic(topic, sizeof(topic), job);
    format_job_payload(payload, sizeof(payload), job);

    ESP_LOGI(TAG, "Dispatching job #%" PRIu32 " to transport '%s'", job->req_seq, s_active_transport->name);
    (void)s_active_transport->publish(topic, payload, 0);
}

/* --- Queue and Worker Task --- */

#ifdef UI_SIM
static CRITICAL_SECTION s_q_lock;
static CONDITION_VARIABLE s_q_cv;
static hub_job_t s_queue[HUB_OUTBOX_QUEUE_LEN];
static uint8_t s_q_head;
static uint8_t s_q_tail;
static uint8_t s_q_count;
static HANDLE s_hub_thread;

static bool q_push_sim(const hub_job_t *job)
{
    bool ok = false;

    EnterCriticalSection(&s_q_lock);
    if (s_q_count < HUB_OUTBOX_QUEUE_LEN) {
        s_queue[s_q_tail] = *job;
        s_q_tail = (uint8_t)((s_q_tail + 1) % HUB_OUTBOX_QUEUE_LEN);
        s_q_count++;
        ok = true;
        WakeConditionVariable(&s_q_cv);
    }
    LeaveCriticalSection(&s_q_lock);
    return ok;
}

static bool q_pop_sim(hub_job_t *out)
{
    bool ok = false;

    EnterCriticalSection(&s_q_lock);
    while (s_q_count == 0) {
        SleepConditionVariableCS(&s_q_cv, &s_q_lock, INFINITE);
    }
    if (s_q_count > 0) {
        *out = s_queue[s_q_head];
        s_q_head = (uint8_t)((s_q_head + 1) % HUB_OUTBOX_QUEUE_LEN);
        s_q_count--;
        ok = true;
    }
    LeaveCriticalSection(&s_q_lock);
    return ok;
}

static DWORD WINAPI hub_worker_thread(LPVOID arg)
{
    hub_job_t job;
    (void)arg;

    ESP_LOGI(TAG, "Simulator hub worker thread started");
    while (1) {
        if (q_pop_sim(&job)) {
            dispatch_job(&job);
        }
    }
    return 0;
}
#else
static QueueHandle_t s_hub_queue;
static TaskHandle_t s_hub_task;

static void hub_worker_task(void *arg)
{
    hub_job_t job;
    (void)arg;

    ESP_LOGI(TAG, "FreeRTOS hub task started on Core 0");
    while (1) {
        if (xQueueReceive(s_hub_queue, &job, portMAX_DELAY) == pdTRUE) {
            dispatch_job(&job);
        }
    }
}
#endif

bool hub_enqueue_action(const hub_job_t *job)
{
    bool ok;

    if (job == NULL) {
        return false;
    }
#ifdef UI_SIM
    ok = q_push_sim(job);
#else
    if (s_hub_queue == NULL) {
        return false;
    }
    ok = (xQueueSend(s_hub_queue, job, 0) == pdTRUE);
#endif
    if (ok) {
        ESP_LOGD(TAG, "Enqueued outbox job #%" PRIu32 " (obj=%u act=%d)", job->req_seq, job->obj_id, (int)job->act);
    } else {
        ESP_LOGW(TAG, "Outbox queue full - dropped job #%" PRIu32 " for obj %u", job->req_seq, job->obj_id);
    }
    return ok;
}

hub_status_t hub_get_status(void)
{
    if (s_active_transport && s_active_transport->status) {
        return s_active_transport->status();
    }
    return HUB_STATUS_DISCONNECTED;
}

void hub_set_transport(const hub_transport_t *transport)
{
    if (transport != NULL) {
        s_active_transport = transport;
        ESP_LOGI(TAG, "Active transport switched to '%s'", transport->name);
    }
}

bool hub_init(void)
{
    if (s_active_transport && s_active_transport->init) {
        (void)s_active_transport->init();
    }

#ifdef UI_SIM
    InitializeCriticalSection(&s_q_lock);
    InitializeConditionVariable(&s_q_cv);
    s_q_head = 0;
    s_q_tail = 0;
    s_q_count = 0;
    s_hub_thread = CreateThread(NULL, 0, hub_worker_thread, NULL, 0, NULL);
    if (s_hub_thread == NULL) {
        ESP_LOGE(TAG, "Failed to create hub worker thread");
        return false;
    }
    return true;
#else
    BaseType_t ret;

    s_hub_queue = xQueueCreate(HUB_OUTBOX_QUEUE_LEN, sizeof(hub_job_t));
    if (s_hub_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create hub outbox queue");
        return false;
    }

    ret = xTaskCreatePinnedToCore(hub_worker_task, "hub_task", 4096, NULL, 3, &s_hub_task, 0);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create hub_task");
        return false;
    }
    return true;
#endif
}
