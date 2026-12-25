//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "dict.h"

void print_char(char c);
void print_number_space(dint n);
void print_unsigned_number_space(udint n);
void print_number(dint n, int width);
void print_unsigned_number(udint n, int width);
void print_string(const char* str, int len);

void do_less_number_sign(Word* word);
void do_number_sign(Word* word);
void do_number_sign_s(Word* word);
void do_number_sign_greater(Word* word);
void do_hold(Word* word);
void do_holds(Word* word);
void do_sign(Word* word);

void do_count(Word* word);
void do_spaces(Word* word);
