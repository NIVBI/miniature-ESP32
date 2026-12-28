#ifndef LED_H
#define LED_H

#include <stdbool.h>

typedef enum {
    LED_OFF = 0,
    LED_ON = 1
} led_state_t;

typedef struct {
    led_state_t state;
} led_t;

/* Start switched off. Passing NULL is a no-op. */
void led_init(led_t *led);

/* Change the state: OFF -> ON, ON -> OFF. NULL is ignored. */
void led_toggle(led_t *led);

/* Return true when the LED should be on. NULL returns false. */
bool led_is_on(const led_t *led);

#endif /* LED_H */
