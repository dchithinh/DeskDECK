#ifndef SIM_ESP_LOG_H
#define SIM_ESP_LOG_H

#include <stdio.h>
#include <inttypes.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ESP_LOG_COLOR_BLACK   "30"
#define ESP_LOG_COLOR_RED     "31"
#define ESP_LOG_COLOR_GREEN   "32"
#define ESP_LOG_COLOR_BROWN   "33"
#define ESP_LOG_COLOR_BLUE    "34"
#define ESP_LOG_COLOR_PURPLE  "35"
#define ESP_LOG_COLOR_CYAN    "36"
#define ESP_LOG_COLOR(COLOR)  "\033[0;" COLOR "m"
#define ESP_LOG_RESET_COLOR   "\033[0m"

#define ESP_LOGE(tag, format, ...) do { printf(ESP_LOG_COLOR(ESP_LOG_COLOR_RED) "[E][%s] " format ESP_LOG_RESET_COLOR "\n", tag, ##__VA_ARGS__); fflush(stdout); } while (0)
#define ESP_LOGW(tag, format, ...) do { printf(ESP_LOG_COLOR(ESP_LOG_COLOR_BROWN) "[W][%s] " format ESP_LOG_RESET_COLOR "\n", tag, ##__VA_ARGS__); fflush(stdout); } while (0)
#define ESP_LOGI(tag, format, ...) do { printf(ESP_LOG_COLOR(ESP_LOG_COLOR_GREEN) "[I][%s] " format ESP_LOG_RESET_COLOR "\n", tag, ##__VA_ARGS__); fflush(stdout); } while (0)
#define ESP_LOGD(tag, format, ...) do { printf(ESP_LOG_COLOR(ESP_LOG_COLOR_CYAN) "[D][%s] " format ESP_LOG_RESET_COLOR "\n", tag, ##__VA_ARGS__); fflush(stdout); } while (0)
#define ESP_LOGV(tag, format, ...) do { printf("[V][%s] " format "\n", tag, ##__VA_ARGS__); fflush(stdout); } while (0)

static inline const char *esp_err_to_name(int code)
{
    switch (code) {
    case 0: return "ESP_OK";
    case -1: return "ESP_FAIL";
    default: return "ESP_ERR";
    }
}

#ifdef __cplusplus
}
#endif

#endif /* SIM_ESP_LOG_H */
