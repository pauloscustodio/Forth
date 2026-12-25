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
void input_push_str(const char* str, int len);
void input_pop(void);
bool refill_buffer(void);
int get_input_depth(void);

// return address of counted-string+1, with null terminator
// in VM-addressable memory, and length of string in ret-1
const char* push_word(const char* word, int len);

const char* input_get_word(char delimiter,
                           bool skip_leading, bool only_current,
                           int* len);
const char* input_get_word_to_depth(char delimiter, bool skip_leading,
                                    int min_depth, int* len);

void do_word(Word* word);
void do_parse(Word* word);
void do_parse_name(Word* word);
void do_char(Word* word);
void do_bracket_char(Word* word);
void do_to_number(Word* word);

void do_to_in(Word* word);
void do_nr_in(Word* word);
void do_source(Word* word);
void do_source_id(Word* word);
void do_refill(Word* word);
void do_accept(Word* word);
void do_save_input(Word* word);
void do_restore_input(Word* word);
void do_open_paren(Word* word);
void do_backslash(Word* word);
