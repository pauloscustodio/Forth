//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "dict.h"

// control stack entries
enum {
    POS_COLON_START, POS_BEGIN_START, POS_DO_START, POS_CASE_START,

    POS_BEGIN_BACK, POS_DO_BACK,

    POS_IF_FWD, POS_ELSE_FWD, POS_WHILE_FWD,
    POS_DO_FWD, POS_LEAVE_FWD,
    POS_OF_FWD, POS_ENDOF_FWD,
};

void do_colon(Word* word);
void do_colon_no_name(Word* word);
void do_semicolon(Word* word);
void do_immediate(Word* word);
