//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "core.h"
#include "dict.h"
#include "double.h"
#include "mem.h"
#include "output.h"
#include "stack.h"
#include "tools.h"
#include "user.h"

static char* numbuf_ptr = NULL;

static void append_char(char c) {
    if (numbuf_ptr == NULL) {
        do_less_number_sign(NULL);
    }
    if (numbuf_ptr - 1 == user->numbuf) {
        die("Number buffer overflow");
    }
    *(--numbuf_ptr) = c;
}

static void append_digit(int digit) {
    char c = (digit < 10) ? (char)('0' + digit) : (char)('A' + digit - 10);
    append_char(c);
}

void do_less_number_sign(Word* word) {
    (void)word;
    numbuf_ptr = user->numbuf + NUMBER_SZ;
    *(--numbuf_ptr) = '\0';  // null terminator
}

void do_number_sign(Word* word) {
    (void)word;
    udint ud = (udint)dpop();
    int digit = ud % user->base;
    append_digit(digit);
    ud /= (unsigned int)user->base;
    dpush(ud);
}

void do_number_sign_s(Word* word) {
    (void)word;
    do {
        do_number_sign(word);
    }
    while (dpeek(0) != 0);
}

void do_number_sign_greater(Word* word) {
    (void)word;
    (void)dpop();
    push(mem_addr(numbuf_ptr)); // address of the number string
    push((int)(user->numbuf + NUMBER_SZ - 1 -
               numbuf_ptr));    // length of the number string
}

void do_hold(Word* word) {
    (void)word;
    char c = (char)pop();
    append_char(c);
}

void do_holds(Word* word) {
    (void)word;
    int len = pop();
    char* str = mem_ptr(pop());
    for (int i = len - 1; i >= 0; i--) {
        append_char(str[i]);
    }
}

void do_sign(Word* word) {
    (void)word;
    int n = pop();
    if (n < 0) {
        append_char('-');
    }
}

void do_count(Word* word) {
    (void)word;
    const char* cstr = mem_ptr(pop());
    int len = *(unsigned char*)cstr;
    const char* str = cstr + 1;
    push(mem_addr(str));
    push(len);
}

void do_type(Word* word) {
    (void)word;
    int len = pop();
    char* str = mem_ptr(pop());
    printf("%.*s", len, str);
}

void do_space(Word* word) {
    (void)word;
    printf(" ");
}

void do_spaces(Word* word) {
    (void)word;
    int n = pop();
    for (int i = 0; i < n; i++) {
        printf(" ");
    }
}

void do_cr(Word* word) {
    (void)word;
    printf("\n");
}

void do_bl(Word* word) {
    (void)word;
    push(BL);
}

void do_emit(Word* word) {
    (void)word;
    char c = (char)pop();
    putchar(c);
}

void do_dot(Word* word) {
    (void)word;
    int sign = peek(0) < 0 ? -1 : 1;
    do_abs(word);
    do_s_to_d(word);
    do_less_number_sign(word);
    do_number_sign_s(word);
    push(sign);
    do_sign(word);
    do_number_sign_greater(word);
    do_type(word);
    printf(" ");
}
