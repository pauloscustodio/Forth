//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "forth.h"

typedef struct Word Word;

typedef void (*CODE)(Word* word);

struct Word {
    const char* name;
    bool immediate;
    bool hidden;
    bool smudge;
    bool assignable;
    int does;        // xt of the DOES> code
    CODE code;
    int param;
};

#define F_IMMEDIATE 1
#define F_HIDDEN    2

int add_word(const char* name, uint flags, CODE code);
int parse_create(uint flags, CODE code);

// return xt, or -1 if not found
int find_word(const char* name, int len);

void do_find(Word* word);
void do_tick(Word* word);
void do_bracket_tick(Word* word);
void do_to_body(Word* word);

void do_words(Word* word);
Word* get_word(int xt);
Word* get_last_word(void);
int get_last_word_xt(void);

void do_marker(Word* word);
void do_xmarker(Word* word);
void do_create(Word* word);
void do_variable(Word* word);
void do_xdovar(Word* word);
void do_buffer_colon(Word* word);
void do_constant(Word* word);
void do_2constant(Word* word);
void do_value(Word* word);
void do_2value(Word* word);
void do_xconst(Word* word);
void do_x2const(Word* word);
void do_to(Word* word);
void do_does(Word* word);
void do_xdoes_define(Word* word);
void do_xdoes_run(Word* word);
void do_postpone(Word* word);
void do_compile_comma(Word* word);
void do_bracket_compile(Word* word);
