//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2027
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "math.h"
#include "utils.h"
#include <float.h>
#include <limits.h>
#include <math.h>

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

int f_div(int a, int b) {
    int rem = f_mod(a, b);
    int quot = (a - rem) / b;
    return quot;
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

void f_mul_div_mod(int a, int b, int c, int* quot, int* rem) {
    dint prod = (dint)a * (dint)b;
    *quot = (int)f_ddiv(prod, c);
    *rem = (int)f_dmod(prod, c);
}

dint f_m_star_div(dint d, int n1, int n2) {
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

    // Floor a negative, non-integral quotient.
    if (negative && rem != 0) {
        if (magnitude >= (uint64_t)INT64_MAX + 1) {
            die("Division overflow");
        }
        magnitude++;
    }

    // Convert magnitude to signed result
    if (negative) {
        if (magnitude > (uint64_t)INT64_MAX + 1) {
            die("Division overflow");
        }

        if (magnitude == (uint64_t)INT64_MAX + 1) {
            return INT64_MIN;
        }
        else {
            return -(dint)magnitude;
        }
    }
    else {
        if (magnitude > INT64_MAX) {
            die("Division overflow");
        }

        return (dint)magnitude;
    }
}

bool f_within(uint x, uint lo, uint hi) {
    // implement the same logic as Forth's WITHIN word
    return (x - lo) < (hi - lo);
}

void f_represent(double x, int significant_digits,
                 UT_string* digits, int* exponent, bool* is_negative
                ) {
    *exponent = 0;

    // handle sign
    *is_negative = signbit(x);
    x = fabs(x);

    // use scientific notation to extract exponent and digits
    // e.g., "1.234567890123456e+03"
    utstring_clear(digits);
    utstring_printf(digits, "%.*e", significant_digits - 1, x);

    // parse digits and exponent
    char* e_pos = strchr(utstring_body(digits), 'e');
    xassert(e_pos != NULL);
    *exponent = atoi(e_pos + 1) + 1;
    *e_pos = '\0';  // terminate digits before 'e'

    // remove decimal point
    char* dot_pos = strchr(utstring_body(digits), '.');
    if (dot_pos) {
        memmove(dot_pos, dot_pos + 1, strlen(dot_pos));  // remove
    }

    // fix UT_string length
    utstring_len(digits) = strlen(utstring_body(digits));
}

// Bitwise comparison for exact encoding (handles +0 vs -0)
static bool bitwise_equal(double a, double b) {
    _Static_assert(sizeof(double) == sizeof(uint64_t), "Unexpected double size");
    uint64_t ua, ub;
    memcpy(&ua, &a, sizeof(double));
    memcpy(&ub, &b, sizeof(double));
    return ua == ub;
}

bool f_f_tilde(double a, double b, double tolerance) {
    if (tolerance > 0.0) {
        return fabs(a - b) < tolerance;
    }
    else if (fabs(tolerance) < DBL_EPSILON) {
        return bitwise_equal(a, b);
    }
    else {
        double scaled_tolerance =
            fabs(tolerance) * (fabs(a) + fabs(b));
        return fabs(a - b) < scaled_tolerance;
    }
}

