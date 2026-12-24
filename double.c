//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "double.h"
#include "stack.h"
#include "double.h"

void do_s_to_d(Word* word) {
    (void)word;
    int n = pop();
    dint d = (dint)n;
    dpush(d);
}

void do_dabs(Word* word) {
    (void)word;
    dint d = dpop();
    if (d < 0) {
        d = -d;
    }
    dpush(d);
}
