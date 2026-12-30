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
#include "driver/ledc.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "button.h"

#define BOOT_PIN GPIO_NUM_0
#define BL_PIN   GPIO_NUM_1
#define BLINK_MS 500U

static const char *TAG = "button_led";

static volatile uint32_t s_boot_irq_count = 0U;

static void IRAM_ATTR boot_isr_handler(void *arg)
{
    (void)arg;
    s_boot_irq_count++;
}
/* 与微雪官方示例 03_lvgl_brightness 一致：GPIO1 用 LEDC PWM 控制背光亮度，
 * 10-bit 占空比 1023 = 全亮，0 = 全灭。直接用 gpio_set_level 无法驱动背光。 */
static void backlight_pwm_init(void)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .freq_hz = 10000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    const ledc_channel_config_t channel = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .intr_type = LEDC_INTR_DISABLE,
        .gpio_num = BL_PIN,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

static void backlight_set(bool on)
{
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, on ? 1023 : 0));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

static void blink_three_times(void)
{
    for (int i = 0; i < 3; ++i) {
        backlight_set(true);
        vTaskDelay(pdMS_TO_TICKS(BLINK_MS));
        backlight_set(false);
        vTaskDelay(pdMS_TO_TICKS(BLINK_MS));
    }
}

/* W1 背光自检：上电后自动每 2 秒亮/灭，并打印 GPIO1 真实电平，
 * 用来区分「屏幕背光没变化」与「看的是板载常亮指示灯」。 */
static void auto_backlight_demo(void)
{
    for (int i = 0; i < 4; ++i) {
        bool on = (i % 2 == 0);
        backlight_set(on);
        vTaskDelay(1); /* 等 PWM 输出稳定后再读回，避免读到切换前的旧电平 */
        ESP_LOGI(TAG, "AUTO backlight %s (GPIO1 level=%d)",
                 on ? "ON" : "OFF", gpio_get_level(BL_PIN));
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    backlight_set(false);
    ESP_LOGI(TAG, "boot blink done; press BOOT to toggle backlight");
}

void app_main(void)
{
    const gpio_config_t boot_cfg = {
        .pin_bit_mask = (1ULL << BOOT_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE, /* 按下时触发中断，释放时不触发 */
    };
    ESP_ERROR_CHECK(gpio_config(&boot_cfg));
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(BOOT_PIN, boot_isr_handler, NULL));

    const gpio_config_t bl_cfg = {
        .pin_bit_mask = (1ULL << BL_PIN),
        /* 同时开启输入使能，gpio_get_level() 才能读回引脚真实电平用于调试。 */
        .mode = GPIO_MODE_INPUT_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&bl_cfg));
    backlight_pwm_init();
    backlight_set(false);

    blink_three_times();
    auto_backlight_demo();

    button_t button;
    button_init(&button);
    int backlight_on = 0;
    uint32_t last_report_ms = 0U;
    int last_boot_level = gpio_get_level(BOOT_PIN);
    uint32_t last_irq_count = 0U;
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

     uint32_t irq_count = s_boot_irq_count;   /* 取一次快照 */
        if (irq_count != last_irq_count) {
            last_irq_count = irq_count;
            ESP_LOGI(TAG, "IRQ triggered (count=%lu)", (unsigned long)irq_count);
            backlight_on = !backlight_on;
            backlight_set(backlight_on != 0);
            vTaskDelay(1);   /* 等 PWM 稳定再读回电平 */
            ESP_LOGI(TAG, "backlight %s (GPIO1 level=%d)",
                     backlight_on ? "ON" : "OFF", gpio_get_level(BL_PIN));
        }
        vTaskDelay(1);       /* 必须留在循环内，否则触发看门狗 */
    }
}
