#ifndef BUTTON_H
#define BUTTON_H

#include <stdbool.h>
#include <stdint.h>

/* A raw level must stay unchanged for this long before it is accepted. */
#define BUTTON_DEBOUNCE_MS 20U

typedef struct {
    bool stable_pressed;       /* debounced state seen by the application */
    bool candidate_pressed;    /* latest raw level being timed */
    uint32_t candidate_since_ms; /* time the candidate level was first seen */
} button_t;

/* Reset to released. Passing NULL is a no-op. */
void button_init(button_t *button);

/* Return the debounced state. NULL returns false (invalid button). */
bool button_is_pressed(const button_t *button);

/*
 * Feed one raw sample (true = pressed) stamped with a millisecond counter.
 * The counter may wrap around from UINT32_MAX to 0.
 *
 * Returns true exactly once, on the transition from released to pressed,
 * after the raw level has stayed pressed for BUTTON_DEBOUNCE_MS.
 * A stable release and any glitch shorter than that return false.
 * Passing NULL is a safe no-op and returns false.
 */
bool button_update(button_t *button, bool raw_pressed, uint32_t now_ms);

#endif /* BUTTON_H */
