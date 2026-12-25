//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "dict.h"

void push(int n);
int pop(void);
int peek(int depth);
void roll(int depth);

void dpush(dint d);
dint dpop(void);
dint dpeek(int depth);

int stack_depth(void);
void clear_stack(void);

void rpush(int n);
int rpop(void);
int rpeek(int depth);

void rdpush(dint d);
dint rdpop(void);
dint rdpeek(int depth);

int rstack_depth(void);
void clear_rstack(void);

void xt_push(int* xt);
int* xt_pop(void);
int* xt_peek(int depth);

int xt_stack_depth(void);
void clear_xt_stack(void);

void cs_push(int n);
int cs_pop(void);
int cs_peek(int depth);
int cs_stack_depth(void);
void clear_cs_stack(void);

void do_dot_s(Word* word);
void do_dot_rs(Word* word);
