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
void comma(int n);
int here(void);

void do_fetch(Word* word);
void do_store(Word* word);
