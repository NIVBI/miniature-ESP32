#include "led.h"

#include <stddef.h>

void led_init(led_t *led)
{
    if (led == NULL) {
        return;
    }

    led->state = LED_OFF;
}

void led_toggle(led_t *led)
{
    if (led == NULL) {
        return;
    }

    led->state = (led->state == LED_ON) ? LED_OFF : LED_ON;
}

bool led_is_on(const led_t *led)
{
    return (led != NULL) && (led->state == LED_ON);
}
