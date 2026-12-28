#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>

/*
 * Fixed-capacity ring buffer for the PC exercise.
 * Capacity must be a positive compile-time constant.
 */
#define RING_BUFFER_CAPACITY 8U

typedef struct {
    int data[RING_BUFFER_CAPACITY];
    size_t head;   /* index where the next item will be written */
    size_t tail;   /* index of the next item to be read */
    size_t count;  /* number of items currently stored */
} ring_buffer_t;

/* Reset the buffer to the empty state. Passing NULL is a no-op. */
void ring_buffer_init(ring_buffer_t *rb);

/* Return true if the buffer is empty. NULL returns false (invalid buffer). */
bool ring_buffer_is_empty(const ring_buffer_t *rb);

/* Return true if the buffer is full. NULL returns false (invalid buffer). */
bool ring_buffer_is_full(const ring_buffer_t *rb);

/*
 * Append one item. Return false when rb is NULL or the buffer is full;
 * a failed push leaves the stored contents unchanged.
 */
bool ring_buffer_push(ring_buffer_t *rb, int value);

/*
 * Remove the oldest item into *out_value. Return false when rb or out_value
 * is NULL, or when the buffer is empty. A failed pop leaves *out_value and
 * the buffer unchanged.
 */
bool ring_buffer_pop(ring_buffer_t *rb, int *out_value);

#endif /* RING_BUFFER_H */
