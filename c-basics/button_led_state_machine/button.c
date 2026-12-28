#include "button.h"

#include <stddef.h>

void button_init(button_t *button)
{
    if (button == NULL) {
        return;
    }

    button->stable_pressed = false;
    button->candidate_pressed = false;
    button->candidate_since_ms = 0U;
}

bool button_is_pressed(const button_t *button)
{
    return (button != NULL) && button->stable_pressed;
}

bool button_update(button_t *button, bool raw_pressed, uint32_t now_ms)
{
    if (button == NULL) {
        return false;
    }

    /* A changed raw level starts a new timing window. Bounces restart it. */
    if (raw_pressed != button->candidate_pressed) {
        button->candidate_pressed = raw_pressed;
        button->candidate_since_ms = now_ms;
        return false;
    }

    if (button->candidate_pressed == button->stable_pressed) {
        return false;
    }

    /*
     * Unsigned subtraction gives the elapsed time even when now_ms wrapped
     * past UINT32_MAX. This is valid while the gap is below 2^31 ms.
     */
    if ((uint32_t)(now_ms - button->candidate_since_ms) < BUTTON_DEBOUNCE_MS) {
        return false;
    }

    button->stable_pressed = button->candidate_pressed;
    return button->stable_pressed; /* true only for an accepted press */
}
