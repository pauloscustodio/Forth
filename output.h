//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "dict.h"

void do_dot(Word* word);

void do_less_number_sign(Word* word);
void do_number_sign(Word* word);
void do_number_sign_s(Word* word);
void do_number_sign_greater(Word* word);
void do_hold(Word* word);
void do_holds(Word* word);
void do_sign(Word* word);

void do_count(Word* word);
void do_type(Word* word);
void do_space(Word* word);
void do_spaces(Word* word);
void do_cr(Word* word);
void do_bl(Word* word);
void do_emit(Word* word);
