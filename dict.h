//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "forth.h"

int add_word(const char* name, uint flags, CODE code);
int parse_create(uint flags, CODE code);
// return xt, or -1 if not found
int find_word(const char* name, int len);
Word* get_word(int xt);
Word* get_last_word(void);
int get_last_word_xt(void);
int get_dict_depth(void);
void set_dict_depth(int count);

void do_words(Word* word);
