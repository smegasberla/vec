/*
 * test_vec.c — Test suite for vec.h (DEFINE_VEC)
 *
 * Compile:
 *     cc -std=c11 -Wall -Wextra test_vec.c -o test_vec
 * Run:
 *     ./test_vec
 *
 * Note: This assumes you fixed:
 *   1. _set signature to (NAME *v, size_t i, TYPE value) with `i >= v->length` check.
 *   2. _free sets `v->data = NULL;` after `free(v->data);`.
 *
 * If your _set still takes (v, value, i), swap those two args in the _set tests below.
 */

#include "vec.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* -------------------------------------------------------------------------
 * Test framework
 * ---------------------------------------------------------------------- */

static int g_tests_run    = 0;
static int g_tests_passed = 0;
static int g_tests_failed = 0;

#define ASSERT(cond) do { \
        if (!(cond)) { \
            fprintf(stderr, "\n    ASSERT FAILED: %s:%d: %s\n", \
                    __FILE__, __LINE__, #cond); \
            return false; \
        } \
    } while (0)

#define RUN_TEST(fn) do { \
        g_tests_run++; \
        printf("  %-38s ", #fn); \
        fflush(stdout); \
        if (fn()) { \
            g_tests_passed++; \
            printf("PASS\n"); \
        } else { \
            g_tests_failed++; \
            printf("FAIL\n"); \
        } \
    } while (0)

/* -------------------------------------------------------------------------
 * Instantiate containers for multiple types
 * ---------------------------------------------------------------------- */

DEFINE_VEC(int,    vec_int)
DEFINE_VEC(double, vec_double)

typedef struct {
    int x;
    int y;
} point_t;

DEFINE_VEC(point_t, vec_point)
DEFINE_VEC(char *,  vec_str)

/* -------------------------------------------------------------------------
 * vec_int tests
 * ---------------------------------------------------------------------- */

static bool test_empty_initial_state(void) {
    vec_int v = {0};

    ASSERT(v.data == NULL);
    ASSERT(v.length == 0);
    ASSERT(v.capacity == 0);

    ASSERT(vec_int_is_empty(&v));
    ASSERT(vec_int_first(&v) == NULL);
    ASSERT(vec_int_last(&v) == NULL);
    ASSERT(vec_int_get(&v, 0) == NULL);

    /* Removing / clearing / setting an empty vector fails gracefully */
    ASSERT(!vec_int_pop(&v, 0));
    ASSERT(!vec_int_pop_last(&v));
    ASSERT(!vec_int_set(&v, 0, 42));
    ASSERT(!vec_int_clear(&v));

    /* Freeing an unallocated vector returns false, does not crash */
    ASSERT(!vec_int_free(&v));

    return true;
}

static bool test_push_and_get(void) {
    vec_int v = {0};

    ASSERT(vec_int_push(&v, 10));
    ASSERT(vec_int_push(&v, 20));
    ASSERT(vec_int_push(&v, 30));

    ASSERT(v.length == 3);
    ASSERT(v.capacity >= 3);
    ASSERT(!vec_int_is_empty(&v));

    ASSERT(*vec_int_get(&v, 0) == 10);
    ASSERT(*vec_int_get(&v, 1) == 20);
    ASSERT(*vec_int_get(&v, 2) == 30);

    /* Out-of-bounds get */
    ASSERT(vec_int_get(&v, 3) == NULL);
    ASSERT(vec_int_get(&v, 100) == NULL);

    /* first / last */
    ASSERT(*vec_int_first(&v) == 10);
    ASSERT(*vec_int_last(&v) == 30);

    vec_int_free(&v);
    return true;
}

static bool test_growth(void) {
    vec_int v = {0};
    const int N = 2000;

    for (int i = 0; i < N; i++) {
        ASSERT(vec_int_push(&v, i * 3));
    }

    ASSERT(v.length == (size_t)N);
    ASSERT(v.capacity >= (size_t)N);

    for (int i = 0; i < N; i++) {
        int *p = vec_int_get(&v, (size_t)i);
        ASSERT(p != NULL);
        ASSERT(*p == i * 3);
    }

    vec_int_free(&v);
    return true;
}

static bool test_set(void) {
    vec_int v = {0};
    ASSERT(vec_int_push(&v, 1));
    ASSERT(vec_int_push(&v, 2));
    ASSERT(vec_int_push(&v, 3));

    /* Valid set */
    ASSERT(vec_int_set(&v, 99, 1));
    ASSERT(*vec_int_get(&v, 1) == 99);
    ASSERT(v.length == 3); /* length must not change */

    /* First and last */
    ASSERT(vec_int_set(&v, 11, 0));
    ASSERT(vec_int_set(&v, 33, 2));
    ASSERT(*vec_int_first(&v) == 11);
    ASSERT(*vec_int_last(&v) == 33);

    /* Out-of-bounds set fails and does not corrupt */
    ASSERT(!vec_int_set(&v, 3, 1234));
    ASSERT(!vec_int_set(&v, 999, 1234));
    ASSERT(v.length == 3);
    ASSERT(*vec_int_get(&v, 2) == 33);

    vec_int_free(&v);
    return true;
}

static bool test_pop_at_index(void) {
    vec_int v = {0};
    for (int i = 0; i < 5; i++) vec_int_push(&v, i * 10);
    /* [0, 10, 20, 30, 40] */

    /* Pop middle (index 2 -> 20) */
    ASSERT(vec_int_pop(&v, 2));
    ASSERT(v.length == 4);
    ASSERT(*vec_int_get(&v, 0) == 0);
    ASSERT(*vec_int_get(&v, 1) == 10);
    ASSERT(*vec_int_get(&v, 2) == 30);
    ASSERT(*vec_int_get(&v, 3) == 40);

    /* Pop first (index 0 -> 0) */
    ASSERT(vec_int_pop(&v, 0));
    ASSERT(v.length == 3);
    ASSERT(*vec_int_get(&v, 0) == 10);
    ASSERT(*vec_int_get(&v, 1) == 30);
    ASSERT(*vec_int_get(&v, 2) == 40);

    /* Pop last by index (index 2 -> 40) */
    ASSERT(vec_int_pop(&v, 2));
    ASSERT(v.length == 2);
    ASSERT(*vec_int_get(&v, 0) == 10);
    ASSERT(*vec_int_get(&v, 1) == 30);

    /* Out-of-bounds pop fails */
    ASSERT(!vec_int_pop(&v, 2));
    ASSERT(!vec_int_pop(&v, 100));
    ASSERT(v.length == 2);

    vec_int_free(&v);
    return true;
}

static bool test_pop_last(void) {
    vec_int v = {0};

    /* Popping empty fails without underflow */
    ASSERT(!vec_int_pop_last(&v));
    ASSERT(v.length == 0);

    ASSERT(vec_int_push(&v, 7));
    ASSERT(v.length == 1);
    ASSERT(vec_int_pop_last(&v));
    ASSERT(v.length == 0);
    ASSERT(vec_int_is_empty(&v));

    /* Underflow check: length stays 0, not SIZE_MAX */
    ASSERT(!vec_int_pop_last(&v));
    ASSERT(v.length == 0);

    /* Can push again after popping to empty */
    ASSERT(vec_int_push(&v, 42));
    ASSERT(v.length == 1);
    ASSERT(*vec_int_get(&v, 0) == 42);

    vec_int_free(&v);
    return true;
}

static bool test_clear_and_reuse(void) {
    vec_int v = {0};
    for (int i = 0; i < 100; i++) vec_int_push(&v, i);

    size_t old_cap = v.capacity;
    ASSERT(v.length == 100);

    ASSERT(vec_int_clear(&v));
    ASSERT(v.length == 0);
    ASSERT(vec_int_is_empty(&v));
    ASSERT(v.capacity == old_cap); /* capacity retained */
    ASSERT(v.data != NULL);

    /* Clearing already-empty returns false */
    ASSERT(!vec_int_clear(&v));

    /* Reusing after clear */
    ASSERT(vec_int_push(&v, 123));
    ASSERT(v.length == 1);
    ASSERT(*vec_int_get(&v, 0) == 123);

    vec_int_free(&v);
    return true;
}

static bool test_free_and_double_free(void) {
    vec_int v = {0};
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);

    ASSERT(vec_int_free(&v));
    ASSERT(v.data == NULL);
    ASSERT(v.length == 0);
    ASSERT(v.capacity == 0);

    /* Second free must be a safe no-op returning false */
    ASSERT(!vec_int_free(&v));

    /* Reusing after free works */
    ASSERT(vec_int_push(&v, 99));
    ASSERT(*vec_int_get(&v, 0) == 99);
    vec_int_free(&v);

    return true;
}

/* -------------------------------------------------------------------------
 * Other types (double, struct, char*)
 * ---------------------------------------------------------------------- */

static bool test_vec_double(void) {
    vec_double v = {0};
    ASSERT(vec_double_push(&v, 3.14));
    ASSERT(vec_double_push(&v, -2.5));
    ASSERT(vec_double_push(&v, 0.0));

    ASSERT(v.length == 3);
    ASSERT(fabs(*vec_double_get(&v, 0) - 3.14) < 1e-9);
    ASSERT(fabs(*vec_double_get(&v, 1) - (-2.5)) < 1e-9);
    ASSERT(fabs(*vec_double_get(&v, 2) - 0.0) < 1e-9);

    /* Pop middle shifts correctly with sizeof(double) */
    ASSERT(vec_double_pop(&v, 1));
    ASSERT(v.length == 2);
    ASSERT(fabs(*vec_double_get(&v, 1) - 0.0) < 1e-9);

    vec_double_free(&v);
    return true;
}

static bool test_vec_struct(void) {
    vec_point v = {0};
    point_t a = {1, 2};
    point_t b = {3, 4};
    point_t c = {5, 6};

    ASSERT(vec_point_push(&v, a));
    ASSERT(vec_point_push(&v, b));
    ASSERT(vec_point_push(&v, c));

    ASSERT(v.length == 3);
    ASSERT(vec_point_get(&v, 0)->x == 1 && vec_point_get(&v, 0)->y == 2);
    ASSERT(vec_point_get(&v, 2)->x == 5 && vec_point_get(&v, 2)->y == 6);

    /* Set a struct */
    point_t d = {9, 10};
    ASSERT(vec_point_set(&v, d, 1));
    ASSERT(vec_point_get(&v, 1)->x == 9 && vec_point_get(&v, 1)->y == 10);

    /* Pop first struct -> memmove count uses sizeof(point_t) */
    ASSERT(vec_point_pop(&v, 0));
    ASSERT(v.length == 2);
    ASSERT(vec_point_first(&v)->x == 9 && vec_point_first(&v)->y == 10);
    ASSERT(vec_point_last(&v)->x == 5 && vec_point_last(&v)->y == 6);

    vec_point_free(&v);
    return true;
}

static bool test_vec_pointer(void) {
    vec_str v = {0};
    char *s1 = "hello";
    char *s2 = "world";

    ASSERT(vec_str_push(&v, s1));
    ASSERT(vec_str_push(&v, s2));

    ASSERT(strcmp(*vec_str_get(&v, 0), "hello") == 0);
    ASSERT(strcmp(*vec_str_get(&v, 1), "world") == 0);

    ASSERT(vec_str_pop_last(&v));
    ASSERT(v.length == 1);
    ASSERT(strcmp(*vec_str_first(&v), "hello") == 0);

    vec_str_free(&v);
    return true;
}

static bool test_insert(void) {
    vec_int v = {0};

    /* Insert into an empty vector (should allocate and become index 0) */
    ASSERT(vec_int_insert(&v, 10, 0));
    ASSERT(v.length == 1);
    ASSERT(*vec_int_get(&v, 0) == 10);

    /* Insert at beginning (index 0) — everything shifts right */
    ASSERT(vec_int_insert(&v, 5, 0));
    ASSERT(v.length == 2);
    ASSERT(*vec_int_get(&v, 0) == 5);
    ASSERT(*vec_int_get(&v, 1) == 10);

    /* Insert at end (index == length) — appends */
    ASSERT(vec_int_insert(&v, 30, 2));
    ASSERT(v.length == 3);
    ASSERT(*vec_int_get(&v, 0) == 5);
    ASSERT(*vec_int_get(&v, 1) == 10);
    ASSERT(*vec_int_get(&v, 2) == 30);

    /* Insert in the middle — tail shifts right */
    ASSERT(vec_int_insert(&v, 20, 1));
    ASSERT(v.length == 4);
    ASSERT(*vec_int_get(&v, 0) == 5);
    ASSERT(*vec_int_get(&v, 1) == 20);
    ASSERT(*vec_int_get(&v, 2) == 10);
    ASSERT(*vec_int_get(&v, 3) == 30);

    /* first / last reflect the shifted contents */
    ASSERT(*vec_int_first(&v) == 5);
    ASSERT(*vec_int_last(&v) == 30);

    /* Out-of-bounds insert fails and leaves vector unchanged */
    ASSERT(!vec_int_insert(&v, 5, 999));
    ASSERT(!vec_int_insert(&v, 100, 999));
    ASSERT(v.length == 4);
    ASSERT(*vec_int_get(&v, 0) == 5);
    ASSERT(*vec_int_get(&v, 1) == 20);
    ASSERT(*vec_int_get(&v, 2) == 10);
    ASSERT(*vec_int_get(&v, 3) == 30);

    
    for (int k = 0; k < 100; k++) {
        ASSERT(vec_int_insert(&v, k, 0));
    }
    
    ASSERT(v.length == 104);
    ASSERT(*vec_int_get(&v, 0) == 99);
    ASSERT(*vec_int_get(&v, 99) == 0);
    ASSERT(*vec_int_get(&v, 100) == 5);
    ASSERT(*vec_int_get(&v, 103) == 30);

    vec_int_free(&v);
    return true;
}

static bool test_insert_struct(void) {
    vec_point v = {0};

    point_t a = {1, 2};
    point_t b = {3, 4};
    point_t c = {5, 6};

    ASSERT(vec_point_push(&v, a));
    ASSERT(vec_point_push(&v, b));

    /* Insert in middle with a non-1-byte type: checks memmove count uses sizeof *v->data */
    ASSERT(vec_point_insert(&v, c, 1));
    ASSERT(v.length == 3);

    ASSERT(vec_point_get(&v, 0)->x == 1 && vec_point_get(&v, 0)->y == 2);
    ASSERT(vec_point_get(&v, 1)->x == 5 && vec_point_get(&v, 1)->y == 6);
    ASSERT(vec_point_get(&v, 2)->x == 3 && vec_point_get(&v, 2)->y == 4);

    vec_point_free(&v);
    return true;
}

/* -------------------------------------------------------------------------
 * main
 * ---------------------------------------------------------------------- */

int main(void) {
    printf("vec.h test suite\n");
    printf("================\n\n");

    printf("vec_int:\n");
    RUN_TEST(test_empty_initial_state);
    RUN_TEST(test_push_and_get);
    RUN_TEST(test_growth);
    RUN_TEST(test_set);
    RUN_TEST(test_pop_at_index);
    RUN_TEST(test_pop_last);
    RUN_TEST(test_clear_and_reuse);
    RUN_TEST(test_free_and_double_free);

    printf("\nOther types:\n");
    RUN_TEST(test_vec_double);
    RUN_TEST(test_vec_struct);
    RUN_TEST(test_vec_pointer);
    
    RUN_TEST(test_insert);
    RUN_TEST(test_insert_struct);

    printf("\nResult: %d passed, %d failed (%d total)\n",
           g_tests_passed, g_tests_failed, g_tests_run);

    return g_tests_failed > 0 ? 1 : 0;
}