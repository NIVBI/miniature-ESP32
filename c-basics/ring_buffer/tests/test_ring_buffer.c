#include "ring_buffer.h"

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

static void test_init_state(void)
{
    ring_buffer_t rb;

    ring_buffer_init(&rb);
    CHECK(ring_buffer_is_empty(&rb));
    CHECK(!ring_buffer_is_full(&rb));
    CHECK(rb.count == 0U);
    CHECK(rb.head == 0U);
    CHECK(rb.tail == 0U);
}

static void test_fifo_and_capacity(void)
{
    ring_buffer_t rb;
    int out_value = -1;

    ring_buffer_init(&rb);

    for (size_t i = 1U; i <= RING_BUFFER_CAPACITY; ++i) {
        CHECK(ring_buffer_push(&rb, (int)(i * 10U)));
    }
    CHECK(ring_buffer_is_full(&rb));
    CHECK(!ring_buffer_is_empty(&rb));

    /* A push to a full buffer must fail without changing the stored items. */
    CHECK(!ring_buffer_push(&rb, 999));

    for (size_t i = 1U; i <= RING_BUFFER_CAPACITY; ++i) {
        CHECK(ring_buffer_pop(&rb, &out_value));
        CHECK(out_value == (int)(i * 10U));
    }
    CHECK(ring_buffer_is_empty(&rb));
    CHECK(!ring_buffer_is_full(&rb));
}

static void test_empty_pop_keeps_output(void)
{
    ring_buffer_t rb;
    int out_value = -1;

    ring_buffer_init(&rb);
    CHECK(!ring_buffer_pop(&rb, &out_value));
    CHECK(out_value == -1);
    CHECK(ring_buffer_is_empty(&rb));
    CHECK(rb.count == 0U);
}

static void test_wraparound(void)
{
    ring_buffer_t rb;
    int out_value = -1;
    const int expected[] = {4, 5, 6, 7, 8, 9, 10, 11};

    ring_buffer_init(&rb);
    for (int i = 1; i <= 8; ++i) {
        CHECK(ring_buffer_push(&rb, i));
    }

    /* Remove the three oldest items: 1, 2, 3. */
    for (int i = 1; i <= 3; ++i) {
        CHECK(ring_buffer_pop(&rb, &out_value));
        CHECK(out_value == i);
    }

    /* These pushes wrap around the end of the internal array. */
    for (int i = 9; i <= 11; ++i) {
        CHECK(ring_buffer_push(&rb, i));
    }
    CHECK(ring_buffer_is_full(&rb));
    CHECK(!ring_buffer_push(&rb, 12));

    for (size_t i = 0U; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        CHECK(ring_buffer_pop(&rb, &out_value));
        CHECK(out_value == expected[i]);
    }
    CHECK(ring_buffer_is_empty(&rb));
    CHECK(rb.head == rb.tail);
}

static void test_invalid_arguments(void)
{
    ring_buffer_t rb;
    int out_value = 123;

    ring_buffer_init(NULL); /* must be a safe no-op */
    CHECK(!ring_buffer_is_empty(NULL));
    CHECK(!ring_buffer_is_full(NULL));
    CHECK(!ring_buffer_push(NULL, 1));
    CHECK(!ring_buffer_pop(NULL, &out_value));
    CHECK(out_value == 123);

    ring_buffer_init(&rb);
    CHECK(!ring_buffer_pop(&rb, NULL));
    CHECK(ring_buffer_is_empty(&rb));
    CHECK(!ring_buffer_push(NULL, 1));
}

int main(void)
{
    test_init_state();
    test_fifo_and_capacity();
    test_empty_pop_keeps_output();
    test_wraparound();
    test_invalid_arguments();

    if (g_failures == 0) {
        printf("PASS: %d checks\n", g_checks);
        return 0;
    }

    printf("FAIL: %d of %d checks failed\n", g_failures, g_checks);
    return 1;
}
