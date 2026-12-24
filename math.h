//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "dict.h"

int f_mod(int a, int b);
int f_div_int(int a, int b);
double f_div_dbl(double a, double b);
dint f_dmod(dint a, dint b);
dint f_ddiv(dint a, dint b);
bool within(uint x, uint lo, uint hi);

void do_div_mod(Word* word);
void do_mul_div_mod(Word* word);
void do_mul_div(Word* word);
void do_ddiv_mod(Word* word);
void do_fm_div_mod(Word* word);
void do_sm_div_rem(Word* word);
void do_um_div_mod(Word* word);
void do_m_star(Word* word);
void do_m_star_slash(Word* word);
void do_within(Word* word);
void do_um_mult(Word* word);
void do_abs(Word* word);
void do_max(Word* word);
void do_min(Word* word);
