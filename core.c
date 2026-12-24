//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "core.h"
#include "dict.h"
#include "stack.h"

void do_abs(Word* word) {
    (void)word;
    int n = pop();
    if (n < 0) {
        n = -n;
    }
    push(n);
}
