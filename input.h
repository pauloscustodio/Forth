//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "dict.h"
#include <stdio.h>

void clear_input(void);

void input_push_fh(FILE* fp);
void input_push_file(const char* filename);
void input_push_str(const char* str);

// return address of counted-string+1, with null terminator
// in VM-addressable memory, and length of string in ret-1
// ret-1: length of string
// ret..ret+len-1: string bytes
// ret+len: null terminator
// return NULL on end of input stream
// if only_current is true, do not read from next input buffer
const char* input_get_word(char delimiter, bool only_current);
void do_word(Word* word);
