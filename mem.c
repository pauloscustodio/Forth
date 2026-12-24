//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "forth.h"
#include "mem.h"
#include "stack.h"
#include "tools.h"

// guarantee alignment of the arena
typedef union {
    long double align;
    void* ptr;
    char bytes[MEM_SZ];
} Arena;
static Arena arena;
#define mem (arena.bytes)

static int mem_bot = 0;
static int mem_top = MEM_SZ;

char* mem_ptr(int addr) {
    if (addr < 0 || addr >= MEM_SZ) {
        die("Invalid address %d", addr);
    }
    return mem + addr;
}

int mem_addr(const void* p) {
    int addr = (int)((const char*)p - mem);
    if (addr < 0 || addr >= MEM_SZ) {
        die("Invalid address %d", addr);
    }
    return addr;
}

char* alloc_bot(int size) {
    int start = ALIGN(mem_bot);
    int end = start + ALIGN(size);

    if (size < 0 || end > mem_top) {
        die("Memory overflow");
    }

    mem_bot = end;
    return mem + start;
}

void comma(int n) {
    int* ptr = (int*)alloc_bot(CELL_SZ);
    *ptr = n;
}

int here(void) {
    return mem_bot;
}

void do_fetch(Word* word) {
    (void)word;
    int addr = pop();
    int* ptr = (int*)mem_ptr(addr);
    push(*ptr);
}

void do_store(Word* word) {
    (void)word;
    int addr = pop();
    int value = pop();
    int* ptr = (int*)mem_ptr(addr);
    *ptr = value;
}
