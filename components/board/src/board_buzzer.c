#include "board/board.h"

#include "bsp/esp-bsp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static QueueHandle_t s_queue;
static SemaphoreHandle_t s_io_mutex;

void board_buzzer_lock(void)
{
    if (s_io_mutex != NULL) (void)xSemaphoreTake(s_io_mutex, portMAX_DELAY);
}

void board_buzzer_unlock(void)
{
    if (s_io_mutex != NULL) (void)xSemaphoreGive(s_io_mutex);
}

static void buzzer_level(esp_io_expander_handle_t expander, uint32_t level)
{
    board_buzzer_lock();
    (void)esp_io_expander_set_level(expander, BSP_BEE_EN, level);
    board_buzzer_unlock();
}

static void buzzer_task(void *arg)
{
    esp_io_expander_handle_t expander = bsp_io_expander_init();
    board_buzzer_pattern_t pattern;
    (void)arg;
    while (1) {
        if (xQueueReceive(s_queue, &pattern, portMAX_DELAY) != pdTRUE) continue;
        if (expander == NULL) continue;
        uint8_t pulses = pattern == BOARD_BUZZ_WORK_END ? 2 :
                         pattern == BOARD_BUZZ_LONG_BREAK_END ? 3 : 1;
        uint16_t on_ms = pattern == BOARD_BUZZ_TOUCH ? 18 :
                         pattern == BOARD_BUZZ_SHORT_BREAK_END ? 140 : 85;
        for (uint8_t i = 0; i < pulses; i++) {
            buzzer_level(expander, 1);
            vTaskDelay(pdMS_TO_TICKS(on_ms));
            buzzer_level(expander, 0);
            if (i + 1 < pulses) vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}

void board_buzzer_init(void)
{
    if (s_queue != NULL) return;
    s_io_mutex = xSemaphoreCreateMutex();
    s_queue = xQueueCreate(4, sizeof(board_buzzer_pattern_t));
    if (s_io_mutex == NULL || s_queue == NULL) return;
    (void)xTaskCreate(buzzer_task, "buzzer", 2048, NULL, 2, NULL);
}

bool board_buzzer_queue(board_buzzer_pattern_t pattern)
{
    return s_queue != NULL && pattern <= BOARD_BUZZ_TOUCH &&
           xQueueSend(s_queue, &pattern, 0) == pdTRUE;
}
