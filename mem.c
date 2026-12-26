//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "forth.h"
#include "mem.h"
#include "stack.h"
#include "utils.h"
#include <string.h>

void do_fetch(Word* word) {
    (void)word;
    int addr = POP();
    int* ptr = (int*)mem_ptr(addr);
    PUSH(*ptr);
}

void do_store(Word* word) {
    (void)word;
    int addr = POP();
    int value = POP();
    int* ptr = (int*)mem_ptr(addr);
    *ptr = value;
}

void do_plus_store(Word* word) {
    (void)word;
    int addr = POP();
    int value = POP();
    int* ptr = (int*)mem_ptr(addr);
    *ptr += value;
}

void do_cstore(Word* word) {
    (void)word;
    int addr = POP();
    char value = (char)POP();
    char* ptr = mem_ptr(addr);
    *ptr = value;
}

void do_cfetch(Word* word) {
    (void)word;
    int addr = POP();
    char* ptr = mem_ptr(addr);
    PUSH((int)(*ptr));
}

void do_two_store(Word* word) {
    (void)word;
    int addr = POP();
    dint value = DPOP();
    dstore(addr, value);
}

void do_two_fetch(Word* word) {
    (void)word;
    int addr = POP();
    DPUSH(dfetch(addr));
}

void do_fill(Word* word) {
    (void)word;
    char value = (char)POP();
    int len = POP();
    int addr = POP();
    char* ptr = mem_ptr(addr);
    if (len > 0) {
        memset(ptr, value, len);
    }
}

void do_erase(Word* word) {
    (void)word;
    int len = POP();
    int addr = POP();
    char* ptr = mem_ptr(addr);
    if (len > 0) {
        memset(ptr, 0, len);
    }
}

void do_move(Word* word) {
    (void)word;
    int len = POP();
    int dest = POP();
    int src = POP();
    char* dest_ptr = mem_ptr(dest);
    char* src_ptr = mem_ptr(src);
    if (len > 0) {
        memmove(dest_ptr, src_ptr, len);
    }
}
