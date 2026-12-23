//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "dict.h"
#include "tools.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

void die(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    fprintf(stderr, "\n");
    va_end(args);
    exit(EXIT_FAILURE);
}

void do_dot_s(Word* word) {
    (void)word;
    printf("( ");
    for (int i = 0; i < vm.sp; i++) {
        printf("%d ", vm.stack[i]);
    }
    printf(")");
}

void do_dot_rs(Word* word) {
    (void)word;
    printf("(R: ");
    for (int i = 0; i < vm.rp; i++) {
        printf("%d ", vm.rstack[i]);
    }
    printf(")");
}
