#include "board/board.h"

#include "bsp/esp-bsp.h"
#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch.h"
#include "esp_log.h"
#include "lvgl.h"

static const char *TAG = "board.disp";
static bool s_disp;

/* RGB + LVGL software rotation flashes a 180° flip on every dirty flush.
 * Mount correction is panel mirror + GT911 mirror instead of lv_disp_set_rotation. */
static void board_mount_180(lv_display_t *disp)
{
    struct {
        int dummy_type;
        esp_lcd_panel_io_handle_t io;
        esp_lcd_panel_handle_t panel;
    } *lcd = lv_display_get_driver_data(disp);
    if (lcd != NULL && lcd->panel != NULL) {
        esp_err_t err = esp_lcd_panel_mirror(lcd->panel, true, true);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "panel mirror 180 failed (%s)", esp_err_to_name(err));
        }
    }
    lv_indev_t *indev = bsp_display_get_input_dev();
    if (indev == NULL) {
        return;
    }
    struct {
        esp_lcd_touch_handle_t tp;
    } *touch = lv_indev_get_driver_data(indev);
    if (touch != NULL && touch->tp != NULL) {
        (void)esp_lcd_touch_set_mirror_x(touch->tp, true);
        (void)esp_lcd_touch_set_mirror_y(touch->tp, true);
    }
}

bool board_display_start(void)
{
    bsp_display_cfg_t cfg = {
        .lvgl_port_cfg = ESP_LVGL_PORT_INIT_CONFIG(),
    };
    cfg.lvgl_port_cfg.task_priority = 5;
    cfg.lvgl_port_cfg.task_stack = 12288;
    cfg.lvgl_port_cfg.task_affinity = 1;

    lv_display_t *disp = bsp_display_start_with_config(&cfg);
    if (disp == NULL) {
        s_disp = false;
        return false;
    }
    (void)bsp_display_backlight_on();
    (void)bsp_display_lock(0);
    board_mount_180(disp);
    bsp_display_unlock();
    s_disp = true;
    board_buzzer_init();
    return true;
}

bool board_display_started(void)
{
    return s_disp;
}

bool board_display_lock(uint32_t timeout_ms)
{
    return bsp_display_lock(timeout_ms);
}

void board_display_unlock(void)
{
    bsp_display_unlock();
}

void board_backlight_set(uint8_t pct)
{
    if (pct > 100) {
        pct = 100;
    }
    if (!s_disp) {
        return;
    }
    board_buzzer_lock();
    (void)bsp_display_brightness_set((int)pct);
    board_buzzer_unlock();
}
