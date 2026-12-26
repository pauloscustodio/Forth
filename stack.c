//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "forth.h"
#include "stack.h"
#include "utils.h"

void do_dot_rs(Word* word) {
    (void)word;
#if 0
    printf("(R: ");
    for (int i = 0; i < rp; i++) {
        printf("%d ", rstack[i]);
    }
    printf(")");
#endif
}

