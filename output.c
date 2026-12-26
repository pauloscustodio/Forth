//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "dict.h"
#include "double.h"
#include "math.h"
#include "mem.h"
#include "output.h"
#include "stack.h"
#include "utils.h"
#include <string.h>

#if 0
void do_less_number_sign(Word* word) {
    (void)word;
    start_number_buffer();
}

void do_number_sign(Word* word) {
    (void)word;
    udint n = (udint)DPOP();
    convert_digit(&n, vm.user->base);
    DPUSH(n);
}

void do_number_sign_s(Word* word) {
    (void)word;
    udint n = (udint)DPOP();
    convert_all_digits(&n, vm.user->base);
    DPUSH(n);
}

void do_number_sign_greater(Word* word) {
    (void)word;
    (void)DPOP();
    PUSH(mem_addr(numbuf_ptr)); // address of the number string
    PUSH((int)strlen(numbuf_ptr)); // length of the number string
}

void do_hold(Word* word) {
    (void)word;
    char c = (char)POP();
    append_char(c);
}

void do_holds(Word* word) {
    (void)word;
    int len = POP();
    char* str = mem_ptr(POP());
    append_reversed_string(str, len);
}

void do_sign(Word* word) {
    (void)word;
    int n = POP();
    append_sign(n);
}


void do_count(Word* word) {
    (void)word;
    const char* cstr = mem_ptr(POP());
    int len = *(unsigned char*)cstr;
    const char* str = cstr + 1;
    PUSH(mem_addr(str));
    PUSH(len);
}

void do_spaces(Word* word) {
    (void)word;
    int n = POP();
    for (int i = 0; i < n; i++) {
        printf(" ");
    }
}
#endif
