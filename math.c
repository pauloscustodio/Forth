//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "math.h"
#include "stack.h"
#include "tools.h"
#include <limits.h>

#if 0
int f_mod(int a, int b) {
    if (b == 0) {
        die("Division by zero");
    }
    // Handle edge cases where negation does not change the value
    else if (b == INT_MIN) {
        // Only possible remainders are a or a + b, depending on sign
        int ret = a % b;
        if (ret < 0) {
            ret += b;
        }
        return ret;
    }
    else if (a == INT_MIN && b == -1) {
        // Avoid overflow
        return 0;
    }
    else if (b < 0) {
        return -f_mod(-a, -b);
    }
    else {
        int ret = a % b;
        if (ret < 0) {
            ret += b;
        }
        return ret;
    }
}

int f_div_int(int a, int b) {
    int rem = f_mod(a, b);
    int quot = (a - rem) / b;
    return quot;
}

void do_div_mod(Word* word) {
    (void)word;
    int b = pop();
    int a = pop();
    push(f_mod(a, b));
    push(f_div_int(a, b));
}
#endif