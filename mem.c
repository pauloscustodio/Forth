//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "forth.h"
#include "mem.h"
#include "stack.h"
#include "tools.h"
#include <string.h>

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

int fetch(int addr) {
    int* ptr = (int*)mem_ptr(addr);
    return *ptr;
}

dint dfetch(int addr) {
    dint value;
    memcpy(&value, mem_ptr(addr), sizeof(value));
    return value;
}

void store(int addr, int n) {
    int* ptr = (int*)mem_ptr(addr);
    *ptr = n;
}

void dstore(int addr, dint n) {
    memcpy(mem_ptr(addr), &n, sizeof(n));
}

void comma(int n) {
    int* ptr = (int*)alloc_bot(CELL_SZ);
    *ptr = n;
}

void dcomma(dint n) {
    dstore(mem_addr(alloc_bot(sizeof(dint))), n);
}

void c_comma(char c) {
    if (mem_bot + 1 > mem_top) {
        die("Memory overflow");
    }
    char* ptr = mem + mem_bot;
    *ptr = c;
    mem_bot++;
}

char* str_comma(const char* str, int len) {
    char* alloc_ptr = alloc_bot(len + 1);
    memcpy(alloc_ptr, str, len);
    alloc_ptr[len] = '\0'; // null terminator
    return alloc_ptr;
}

int here(void) {
    return mem_bot;
}

void set_here(int addr) {
    if (addr < 0 || addr > mem_top) {
        die("Invalid address %d", addr);
    }
    mem_bot = addr;
}

void align(void) {
    mem_bot = ALIGN(mem_bot);
    if (mem_bot > mem_top) {
        die("Memory overflow");
    }
}

void allot(int size) {
    mem_bot += size;
    if (mem_bot > mem_top) {
        die("Memory overflow");
    }
}

int unused(void) {
    return mem_top - mem_bot;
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

void do_plus_store(Word* word) {
    (void)word;
    int addr = pop();
    int value = pop();
    int* ptr = (int*)mem_ptr(addr);
    *ptr += value;
}

void do_cstore(Word* word) {
    (void)word;
    int addr = pop();
    char value = (char)pop();
    char* ptr = mem_ptr(addr);
    *ptr = value;
}

void do_cfetch(Word* word) {
    (void)word;
    int addr = pop();
    char* ptr = mem_ptr(addr);
    push((int)(*ptr));
}

void do_two_store(Word* word) {
    (void)word;
    int addr = pop();
    dint value = dpop();
    dstore(addr, value);
}

void do_two_fetch(Word* word) {
    (void)word;
    int addr = pop();
    dpush(dfetch(addr));
}

void do_fill(Word* word) {
    (void)word;
    char value = (char)pop();
    int len = pop();
    int addr = pop();
    char* ptr = mem_ptr(addr);
    if (len > 0) {
        memset(ptr, value, len);
    }
}

void do_erase(Word* word) {
    (void)word;
    int len = pop();
    int addr = pop();
    char* ptr = mem_ptr(addr);
    if (len > 0) {
        memset(ptr, 0, len);
    }
}

void do_move(Word* word) {
    (void)word;
    int len = pop();
    int dest = pop();
    int src = pop();
    char* dest_ptr = mem_ptr(dest);
    char* src_ptr = mem_ptr(src);
    if (len > 0) {
        memmove(dest_ptr, src_ptr, len);
    }
}
