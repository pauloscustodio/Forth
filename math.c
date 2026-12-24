//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "math.h"
#include "stack.h"
#include "tools.h"
#include <limits.h>

int f_mod(int a, int b) {
    if (b == 0) {
        die("Division by zero");
    }
    if (a == INT_MIN && b == -1) {
        return 0;
    }

    int r = a % b;

    if (r != 0 && ((a < 0) != (b < 0))) {
        r += b;
    }

    return r;
}

int f_div_int(int a, int b) {
    int rem = f_mod(a, b);
    int quot = (a - rem) / b;
    return quot;
}

double f_div_dbl(double a, double b) {
    return a / b;
}

dint f_dmod(dint a, dint b) {
    if (b == 0) {
        die("Division by zero");
    }
    if (a == DINT_MIN && b == -1) {
        return 0;
    }

    dint r = a % b;

    if (r != 0 && ((a < 0) != (b < 0))) {
        r += b;
    }

    return r;
}

dint f_ddiv(dint a, dint b) {
    if (b == 0) {
        die("Division by zero");
    }
    if (a == INT64_MIN && b == -1) {
        die("Division overflow");
    }

    dint quot = a / b;
    dint rem = a % b;

    if (rem != 0 && ((a < 0) != (b < 0))) {
        quot--;
    }

    return quot;
}

bool within(uint x, uint lo, uint hi) {
    // implement the same logic as Forth's WITHIN word
    return (x - lo) < (hi - lo);
}

void do_div_mod(Word* word) {
    (void)word;
    int b = pop();
    int a = pop();
    push(f_mod(a, b));
    push(f_div_int(a, b));
}

static void mul_div_mod(int a, int b, int c, int* quot, int* rem) {
    dint prod = (dint)a * (dint)b;
    *quot = (int)f_ddiv(prod, c);
    *rem = (int)f_dmod(prod, c);
}

void do_mul_div_mod(Word* word) {
    (void)word;
    int c = pop(), b = pop(), a = pop(), quot, rem;
    mul_div_mod(a, b, c, &quot, &rem);
    push(rem);
    push(quot);
}

void do_mul_div(Word* word) {
    (void)word;
    int c = pop(), b = pop(), a = pop(), quot, rem;
    mul_div_mod(a, b, c, &quot, &rem);
    push(quot);
}

void do_ddiv_mod(Word* word) {
    (void)word;
    dint b = dpop();
    dint a = dpop();

    dint rem = f_dmod(a, b);
    dint quot = f_ddiv(a, b);

    dpush(rem);
    dpush(quot);
}

void do_fm_div_mod(Word* word) {
    (void)word;
    dint n = (dint)pop();
    dint d = dpop();

    dint rem = f_dmod(d, n);
    dint quot = f_ddiv(d, n);

    if (quot < INT_MIN || quot > INT_MAX) {
        die("Division overflow");
    }

    push((int)rem);
    push((int)quot);
}

void do_sm_div_rem(Word* word) {
    (void)word;
    dint n = (dint)pop();
    dint d = dpop();

    if (n == 0) {
        die("Division by zero");
    }
    if (d == INT64_MIN && n == -1) {
        die("Division overflow");
    }

    dint rem = d % n;
    dint quot = d / n;

    if (quot < INT_MIN || quot > INT_MAX) {
        die("Division overflow");
    }

    push((int)rem);
    push((int)quot);
}

void do_um_div_mod(Word* word) {
    (void)word;
    udint n = (uint)pop();
    udint d = dpop();

    if (n == 0) {
        die("Division by zero");
    }

    udint rem = d % n;
    udint quot = d / n;

    if (quot > UINT_MAX) {
        die("Division overflow");
    }

    push((int)(uint)rem);
    push((int)(uint)quot);
}

void do_m_star(Word* word) {
    (void)word;
    dint b = (dint)pop();
    dint a = (dint)pop();

    dpush(a * b);
}

void do_m_star_slash(Word* word) {
    (void)word;
    int n2 = pop();
    int n1 = pop();
    dint d = dpop();

    if (n2 <= 0) {
        die("Division by zero");
    }

    // Determine sign of result
    bool negative = (d < 0) != (n1 < 0);

    // Unsigned magnitudes, safe for INT64_MIN and INT_MIN
    uint64_t a = d < 0 ? UINT64_C(0) - (uint64_t)d : (uint64_t)d;
    uint32_t b = n1 < 0 ? UINT32_C(0) - (uint32_t)n1 : (uint32_t)n1;
    uint32_t divisor = (uint32_t)n2;

    // Multiply 64 x 32 -> 96 bits
    uint64_t p0 = (uint64_t)(uint32_t)a * b;
    uint64_t p1 = (a >> 32) * b;

    uint32_t lo = (uint32_t)p0;
    uint64_t mid = (p0 >> 32) + (uint32_t)p1;
    uint32_t hi = (uint32_t)((p1 >> 32) + (mid >> 32));

    // Divide 96 bits by 32 bits
    uint64_t rem = hi % divisor;
    uint64_t qhi = hi / divisor;

    uint64_t x = (rem << 32) | (uint32_t)mid;
    uint64_t qmid = x / divisor;
    rem = x % divisor;

    x = (rem << 32) | lo;
    uint64_t qlo = x / divisor;
    rem = x % divisor;

    // Quotient must fit in 64 bits
    if (qhi != 0) {
        die("Division overflow");
    }

    uint64_t magnitude = (qmid << 32) | qlo;

    // Convert magnitude to signed result
    if (negative) {
        if (magnitude > (uint64_t)INT64_MAX + 1) {
            die("Division overflow");
        }

        if (magnitude == (uint64_t)INT64_MAX + 1) {
            dpush(INT64_MIN);
        }
        else {
            dpush(-(dint)magnitude);
        }
    }
    else {
        if (magnitude > INT64_MAX) {
            die("Division overflow");
        }

        dpush((dint)magnitude);
    }
}

void do_within(Word* word) {
    (void)word;
    uint hi = pop();
    uint lo = pop();
    uint x = pop();
    push(F_BOOL(within(x, lo, hi)));
}

void do_um_mult(Word* word) {
    (void)word;
    udint b = (uint)pop();
    udint a = (uint)pop();
    udint result = a * b;
    dpush(result);
}

void do_abs(Word* word) {
    (void)word;
    int n = pop();
    if (n < 0) {
        n = -n;
    }
    push(n);
}

void do_max(Word* word) {
    (void)word;
    int b = pop();
    int a = pop();
    push(a > b ? a : b);
}

void do_min(Word* word) {
    (void)word;
    int b = pop();
    int a = pop();
    push(a < b ? a : b);
}
