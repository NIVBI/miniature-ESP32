#include "button.h"
#include "led.h"

#include <stdio.h>

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(condition)                                                   \
    do {                                                                   \
        g_checks++;                                                        \
        if (!(condition)) {                                                \
            printf("FAIL line %d: %s\n", __LINE__, #condition);            \
            g_failures++;                                                  \
        }                                                                  \
    } while (0)

/*
 * Feed the same raw level once per simulated millisecond, inclusive.
 * Each press event toggles the LED, just like the demo main loop.
 */
static int run(button_t *button, led_t *led, bool raw, uint32_t from_ms, uint32_t to_ms)
{
    int events = 0;

    for (uint32_t now_ms = from_ms; now_ms <= to_ms; ++now_ms) {
        if (button_update(button, raw, now_ms)) {
            events++;
            led_toggle(led);
        }
    }

    return events;
}

static void test_init_and_invalid_arguments(void)
{
    button_t button;
    led_t led;

    button_init(NULL);
    CHECK(!button_is_pressed(NULL));
    CHECK(!button_update(NULL, true, 0U));

    led_init(NULL);
    led_toggle(NULL);
    CHECK(!led_is_on(NULL));

    button_init(&button);
    led_init(&led);
    CHECK(!button_is_pressed(&button));
    CHECK(!led_is_on(&led));
}

static void test_press_and_release_need_full_debounce(void)
{
    button_t button;

    button_init(&button);

    CHECK(!button_update(&button, true, 1000U));
    CHECK(!button_update(&button, true, 1019U)); /* only 19 ms */
    CHECK(!button_is_pressed(&button));

    CHECK(button_update(&button, true, 1020U)); /* 20 ms: accepted press */
    CHECK(button_is_pressed(&button));

    /* Holding the button must not generate a press event every sample. */
    CHECK(!button_update(&button, true, 1100U));
    CHECK(!button_update(&button, true, 5000U));
    CHECK(button_is_pressed(&button));

    CHECK(!button_update(&button, false, 6000U));
    CHECK(!button_update(&button, false, 6019U)); /* only 19 ms */
    CHECK(button_is_pressed(&button));

    CHECK(!button_update(&button, false, 6020U)); /* release is not a press event */
    CHECK(!button_is_pressed(&button));
    CHECK(!button_update(&button, false, 6100U));
}

static void test_bounces_and_glitches_are_ignored(void)
{
    button_t button;

    button_init(&button);

    /* Bouncing press: no single high level lasts 20 ms until t = 28. */
    CHECK(!button_update(&button, false, 0U));
    CHECK(!button_update(&button, true, 10U));
    CHECK(!button_update(&button, false, 13U));
    CHECK(!button_update(&button, true, 16U));
    CHECK(!button_update(&button, false, 19U));
    CHECK(!button_update(&button, true, 22U));
    CHECK(!button_update(&button, false, 25U));
    CHECK(!button_update(&button, true, 28U));
    CHECK(!button_update(&button, true, 47U));
    CHECK(button_update(&button, true, 48U)); /* stable for 20 ms */
    CHECK(button_is_pressed(&button));

    /* A 4 ms low glitch while pressed is not a release. */
    CHECK(!button_update(&button, false, 1100U));
    CHECK(!button_update(&button, false, 1119U));
    CHECK(button_is_pressed(&button));
    CHECK(!button_update(&button, true, 1120U));
    CHECK(button_is_pressed(&button));

    /* Bouncing release: accepted only after the last change at t = 2010. */
    CHECK(!button_update(&button, false, 2000U));
    CHECK(!button_update(&button, true, 2003U));
    CHECK(!button_update(&button, false, 2006U));
    CHECK(!button_update(&button, true, 2008U));
    CHECK(!button_update(&button, false, 2010U));
    CHECK(!button_update(&button, false, 2029U));
    CHECK(button_is_pressed(&button));
    CHECK(!button_update(&button, false, 2030U));
    CHECK(!button_is_pressed(&button));

    /* A standalone 8 ms press glitch never becomes a stable press. */
    CHECK(!button_update(&button, true, 3000U));
    CHECK(!button_update(&button, false, 3008U));
    CHECK(!button_is_pressed(&button));
    CHECK(!button_update(&button, false, 3100U));
}

static void test_led_follows_accepted_press_only(void)
{
    button_t button;
    led_t led;

    button_init(&button);
    led_init(&led);

    CHECK(run(&button, &led, true, 100U, 120U) == 1);
    CHECK(button_is_pressed(&button));
    CHECK(led_is_on(&led));

    CHECK(run(&button, &led, true, 121U, 200U) == 0); /* still held */
    CHECK(run(&button, &led, false, 201U, 221U) == 0);
    CHECK(!button_is_pressed(&button));
    CHECK(led_is_on(&led)); /* release does not toggle */

    CHECK(run(&button, &led, true, 300U, 320U) == 1);
    CHECK(!led_is_on(&led));
    CHECK(run(&button, &led, false, 321U, 341U) == 0);
    CHECK(!led_is_on(&led));

    CHECK(run(&button, &led, true, 500U, 520U) == 1);
    CHECK(led_is_on(&led));
    CHECK(run(&button, &led, true, 521U, 600U) == 0);
    CHECK(led_is_on(&led));
    CHECK(run(&button, &led, false, 601U, 621U) == 0);
    CHECK(led_is_on(&led));
}

static void test_millisecond_counter_wraps_around(void)
{
    button_t button;
    uint32_t press_start = 0xFFFFFFF0U;

    button_init(&button);

    /* Press: 0xFFFFFFF0 is 16 ms before the wrap. */
    CHECK(!button_update(&button, true, press_start));
    CHECK(!button_update(&button, true, 0x00000003U)); /* 19 ms elapsed */
    CHECK(!button_is_pressed(&button));
    CHECK(button_update(&button, true, 0x00000004U)); /* 20 ms elapsed */
    CHECK(button_is_pressed(&button));

    /* Release: start just before the wrap and finish after it. */
    CHECK(!button_update(&button, false, 0xFFFFFFFAU));
    CHECK(!button_update(&button, false, 0x0000000DU)); /* 19 ms elapsed */
    CHECK(button_is_pressed(&button));
    CHECK(!button_update(&button, false, 0x0000000EU)); /* 20 ms elapsed */
    CHECK(!button_is_pressed(&button));
}

int main(void)
{
    test_init_and_invalid_arguments();
    test_press_and_release_need_full_debounce();
    test_bounces_and_glitches_are_ignored();
    test_led_follows_accepted_press_only();
    test_millisecond_counter_wraps_around();

    if (g_failures == 0) {
        printf("PASS: %d checks\n", g_checks);
        return 0;
    }

    printf("FAIL: %d of %d checks failed\n", g_failures, g_checks);
    return 1;
}
