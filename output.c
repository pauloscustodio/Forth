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
#include "tools.h"
#include "user.h"
#include <string.h>

static char* numbuf_ptr = NULL;

static void start_number_buffer(void) {
    numbuf_ptr = user->numbuf + NUMBER_SZ;
    *(--numbuf_ptr) = '\0';  // null terminator
}

static void append_char(char c) {
    if (numbuf_ptr == NULL) {
        start_number_buffer();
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

static void convert_digit(udint* n, int base) {
    int digit = (int)(*n % base);
    append_digit(digit);
    *n /= (unsigned int)base;
}

static void convert_all_digits(udint* n, int base) {
    do {
        convert_digit(n, base);
    }
    while (*n != 0);
}

static void append_sign(int n) {
    if (n < 0) {
        append_char('-');
    }
}

static void append_reversed_string(const char* str, int len) {
    for (int i = len - 1; i >= 0; i--) {
        append_char(str[i]);
    }
}

void print_char(char c) {
    putchar(c);
}

void print_number_space(dint n) {
    int sign = (n < 0) ? -1 : 1;
    udint abs_n = (udint)(n * sign);
    start_number_buffer();
    convert_all_digits(&abs_n, user->base);
    append_sign(sign);
    printf("%s ", numbuf_ptr);
}

void print_unsigned_number_space(udint n) {
    start_number_buffer();
    convert_all_digits(&n, user->base);
    printf("%s ", numbuf_ptr);
}

void print_number(dint n, int width) {
    int sign = (n < 0) ? -1 : 1;
    udint abs_n = (udint)(n * sign);
    start_number_buffer();
    convert_all_digits(&abs_n, user->base);
    append_sign(sign);
    int len = (int)strlen(numbuf_ptr);
    for (int i = 0; i < width - len; i++) {
        putchar(BL);
    }
    printf("%s", numbuf_ptr);
}

void print_unsigned_number(udint n, int width) {
    start_number_buffer();
    convert_all_digits(&n, user->base);
    int len = (int)strlen(numbuf_ptr);
    for (int i = 0; i < width - len; i++) {
        putchar(BL);
    }
    printf("%s", numbuf_ptr);
}

void print_string(const char* str, int len) {
    if (len > 0) {
        printf("%.*s", len, str);
    }
}

void do_less_number_sign(Word* word) {
    (void)word;
    start_number_buffer();
}

void do_number_sign(Word* word) {
    (void)word;
    udint n = (udint)dpop();
    convert_digit(&n, user->base);
    dpush(n);
}

void do_number_sign_s(Word* word) {
    (void)word;
    udint n = (udint)dpop();
    convert_all_digits(&n, user->base);
    dpush(n);
}

void do_number_sign_greater(Word* word) {
    (void)word;
    (void)dpop();
    push(mem_addr(numbuf_ptr)); // address of the number string
    push((int)strlen(numbuf_ptr)); // length of the number string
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
    append_reversed_string(str, len);
}

void do_sign(Word* word) {
    (void)word;
    int n = pop();
    append_sign(n);
}


void do_count(Word* word) {
    (void)word;
    const char* cstr = mem_ptr(pop());
    int len = *(unsigned char*)cstr;
    const char* str = cstr + 1;
    push(mem_addr(str));
    push(len);
}

void do_spaces(Word* word) {
    (void)word;
    int n = pop();
    for (int i = 0; i < n; i++) {
        printf(" ");
    }
}
