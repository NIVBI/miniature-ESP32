/* 阶段 0：板载 BOOT 按键 + LCD 背光（当作 LED）的最小验证程序。
 *
 * 引脚来源：微雪官方示例 03_lvgl_brightness/main/main.c
 *   - BOOT 按键：GPIO0，低电平有效（按下 = 0）
 *   - LCD 背光：GPIO1，高电平点亮
 * 这块板子没有独立的用户 LED，用屏幕背光做「点灯」验证，无需额外接线。
 *
 * 消抖逻辑直接复用 c-basics/button_led_state_machine/button.c，
 * 只把 PC 练习里的两个输入换成真实硬件：
 *   raw_pressed <- gpio_get_level(BOOT_PIN) == 0
 *   now_ms      <- esp_timer_get_time() / 1000
 */

#include <stdbool.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "button.h"

#define BOOT_PIN GPIO_NUM_0
#define BL_PIN   GPIO_NUM_1
#define BLINK_MS 500U

static const char *TAG = "button_led";

static void blink_three_times(void)
{
    for (int i = 0; i < 3; ++i) {
        gpio_set_level(BL_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(BLINK_MS));
        gpio_set_level(BL_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(BLINK_MS));
    }
    ESP_LOGI(TAG, "boot blink done; press BOOT to toggle backlight");
}

void app_main(void)
{
    const gpio_config_t boot_cfg = {
        .pin_bit_mask = (1ULL << BOOT_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&boot_cfg));

    const gpio_config_t bl_cfg = {
        .pin_bit_mask = (1ULL << BL_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&bl_cfg));
    gpio_set_level(BL_PIN, 0);

    blink_three_times();

    button_t button;
    button_init(&button);
    int backlight_on = 0;
    uint32_t last_report_ms = 0U;
    int last_boot_level = gpio_get_level(BOOT_PIN);

    while (1) {
        uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000ULL);
        int boot_level = gpio_get_level(BOOT_PIN);
        bool raw_pressed = (boot_level == 0);

        /* W1 调试输出：电平变化立刻打印，另有 5 秒常态心跳确认程序存活。 */
        if (boot_level != last_boot_level) {
            last_boot_level = boot_level;
            ESP_LOGI(TAG, "BOOT level changed -> %d (%s)", boot_level,
                     raw_pressed ? "PRESSED" : "RELEASED");
        } else if ((uint32_t)(now_ms - last_report_ms) >= 5000U) {
            last_report_ms = now_ms;
            ESP_LOGI(TAG, "BOOT level=%d (1=released, 0=pressed)", boot_level);
        }

        if (button_update(&button, raw_pressed, now_ms)) {
            backlight_on = !backlight_on;
            gpio_set_level(BL_PIN, backlight_on ? 1 : 0);
            ESP_LOGI(TAG, "BOOT pressed at %lu ms -> backlight %s",
                     (unsigned long)now_ms, backlight_on ? "ON" : "OFF");
        }
        /* 至少让出 1 个 tick：默认 CONFIG_FREERTOS_HZ=100 时 pdMS_TO_TICKS(1)==0，
         * 会变成不让出 CPU 的死循环，饿死 IDLE0 并触发任务看门狗。 */
        vTaskDelay(1);
    }
}
