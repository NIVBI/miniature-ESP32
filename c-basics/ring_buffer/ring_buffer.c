#include "ring_buffer.h"

void ring_buffer_init(ring_buffer_t *rb)
{
    if (rb == NULL) {
        return;
    }

    rb->head = 0U;
    rb->tail = 0U;
    rb->count = 0U;
}

bool ring_buffer_is_empty(const ring_buffer_t *rb)
{
    return (rb != NULL) && (rb->count == 0U);
}

bool ring_buffer_is_full(const ring_buffer_t *rb)
{
    return (rb != NULL) && (rb->count == RING_BUFFER_CAPACITY);
}

bool ring_buffer_push(ring_buffer_t *rb, int value)
{
    if ((rb == NULL) || ring_buffer_is_full(rb)) {
        return false;
    }

    rb->data[rb->head] = value;
    rb->head++;
    if (rb->head == RING_BUFFER_CAPACITY) {
        rb->head = 0U;
    }
    rb->count++;
    return true;
}

bool ring_buffer_pop(ring_buffer_t *rb, int *out_value)
{
    if ((rb == NULL) || (out_value == NULL) || ring_buffer_is_empty(rb)) {
        return false;
    }

    *out_value = rb->data[rb->tail];
    rb->tail++;
    if (rb->tail == RING_BUFFER_CAPACITY) {
        rb->tail = 0U;
    }
    rb->count--;
    return true;
}
