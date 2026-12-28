#include "button.h"
#include "led.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>

typedef struct {
    uint32_t at_ms;
    bool level;
} raw_edge_t;

/*
 * A hand-written raw button waveform: 1 ms sampling, mechanical bounces on
 * both edges, a short glitch during a press, and a standalone glitch.
 * This is only a PC simulation; no real GPIO is read here.
 */
static const raw_edge_t k_raw_edges[] = {
    {100U, true},  {101U, false}, {102U, true},  {103U, false}, {104U, true},
    {130U, false}, {131U, true},  {132U, false}, {134U, true},
    {400U, false}, {401U, true},  {402U, false}, {403U, true},  {404U, false},
    {600U, true},  {601U, false}, {602U, true},  {603U, false}, {604U, true},
    {700U, false}, {701U, true},  {702U, false}, {703U, true},  {704U, false},
    {800U, true},  {808U, false},
};

int main(void)
{
    const uint32_t end_ms = 900U;
    const size_t edge_count = sizeof(k_raw_edges) / sizeof(k_raw_edges[0]);
    button_t button;
    led_t led;
    bool raw = false;
    bool previous_stable = false;
    size_t next_edge = 0U;

    button_init(&button);
    led_init(&led);

    printf("time(ms) | raw | stable | event | LED\n");

    for (uint32_t now_ms = 0U; now_ms <= end_ms; ++now_ms) {
        bool raw_changed = false;

        while ((next_edge < edge_count) && (k_raw_edges[next_edge].at_ms == now_ms)) {
            raw = k_raw_edges[next_edge].level;
            next_edge++;
            raw_changed = true;
        }

        bool press_event = button_update(&button, raw, now_ms);
        if (press_event) {
            led_toggle(&led);
        }

        bool stable = button_is_pressed(&button);
        if ((now_ms == 0U) || raw_changed || press_event || (stable != previous_stable)) {
            printf("%8" PRIu32 " |  %u  |   %u    | %-5s | %s\n",
                   now_ms,
                   raw ? 1U : 0U,
                   stable ? 1U : 0U,
                   press_event ? "PRESS" : "-",
                   led_is_on(&led) ? "ON" : "OFF");
        }

        previous_stable = stable;
    }

    return 0;
}
