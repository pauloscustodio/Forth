//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "forth.h"

int f_mod(int a, int b);
int f_div(int a, int b);
dint f_dmod(dint a, dint b);
dint f_ddiv(dint a, dint b);
void f_mul_div_mod(int a, int b, int c, int* quot, int* rem);
dint f_m_star_div(dint d, int n1, int n2);
bool f_within(uint x, uint lo, uint hi);
