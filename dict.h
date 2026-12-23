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
int find_word(const char* name);
void do_words(Word* word);
Word* get_word(int xt);
