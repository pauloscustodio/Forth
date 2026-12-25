//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "dict.h"

char* mem_ptr(int addr);
int mem_addr(const void* p);
char* alloc_bot(int size);

int fetch(int addr);
dint dfetch(int addr);
void store(int addr, int n);
void dstore(int addr, dint n);
void comma(int n);
void dcomma(dint n);
void c_comma(char c);
char* str_comma(const char* str, int len);

int here(void);
void set_here(int addr);
void align(void);
void allot(int size);
int unused(void);

void do_fetch(Word* word);
void do_store(Word* word);
void do_plus_store(Word* word);
void do_cstore(Word* word);
void do_cfetch(Word* word);
void do_two_store(Word* word);
void do_two_fetch(Word* word);
void do_fill(Word* word);
void do_erase(Word* word);
void do_move(Word* word);
