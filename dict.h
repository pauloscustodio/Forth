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
    CODE code;
    int param;
};

int add_word(const char* name, bool immediate, CODE code);
int parse_create(bool immediate, CODE code);

// return xt, or -1 if not found
int find_word(const char* name, int len);
void do_find(Word* word);
void do_tick(Word* word);
void do_to_body(Word* word);

void do_words(Word* word);
Word* get_word(int xt);

void do_marker(Word* word);
void do_xmarker(Word* word);
void do_create(Word* word);
void do_variable(Word* word);
void do_xdovar(Word* word);
