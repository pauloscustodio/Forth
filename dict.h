//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "forth.h"

Word* parse_create(int flags, CODE code);
Word* get_word(int xt);
Word* get_last_word(void);
int get_last_word_xt(void);
int get_dict_depth(void);
void set_dict_depth(int count);
