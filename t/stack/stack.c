#include "stack.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

void die(const char* fmt, ...) {
    fprintf(stderr, "Unexpected stack error: %s\n", fmt);
    exit(EXIT_FAILURE);
}

static void check_double(dint value, int low, int high) {
    clear_stack();
    dpush(value);
    assert(stack_depth() == 2);
    assert(peek(0) == high);
    assert(peek(1) == low);
    assert(dpeek(0) == value);
    assert(stack_depth() == 2);
    assert(dpop() == value);
    assert(stack_depth() == 0);

    push(low);
    push(high);
    assert(dpeek(0) == value);
    assert(dpop() == value);
}

int main(void) {
    check_double(0, 0, 0);
    check_double(INT64_C(2147483647), INT32_MAX, 0);
    check_double(INT64_C(2147483648), INT32_MIN, 0);
    check_double(INT64_C(4294967295), -1, 0);
    check_double(INT64_C(4294967296), 0, 1);
    check_double(INT64_MAX, -1, INT32_MAX);
    check_double(INT64_MIN, 0, INT32_MIN);
    check_double(-INT64_C(4294967296), 0, -1);
    check_double(-INT64_C(2147483648), INT32_MIN, -1);
    check_double(-1, -1, -1);

    clear_stack();
    dpush(INT64_C(2147483648));
    dpush(INT64_MIN);
    assert(dpeek(0) == INT64_MIN);
    assert(dpeek(1) == INT64_C(2147483648));
    assert(stack_depth() == 4);
    assert(dpop() == INT64_MIN);
    assert(dpop() == INT64_C(2147483648));
    assert(stack_depth() == 0);
    return 0;
}
