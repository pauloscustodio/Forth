//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "forth.h"

// control stack entries
enum {
    POS_COLON_START, POS_BEGIN_START, POS_DO_START, POS_CASE_START,

    POS_BEGIN_BACK, POS_DO_BACK,

    POS_IF_FWD, POS_ELSE_FWD, POS_WHILE_FWD,
    POS_DO_FWD, POS_LEAVE_FWD,
    POS_OF_FWD, POS_ENDOF_FWD,
};

void f_colon(void);
Word* f_colon_no_name(void);
void f_semicolon(void);
void f_immediate(void);
