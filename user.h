//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "forth.h"

// input buffer
typedef struct InputBuffer {
    char buffer[BUFFER_SZ];
    int size;
    int pos;
} InputBuffer;

typedef struct User {
    int base;                               // BASE
    int state;                              // STATE
    char numbuf[NUMBER_SZ];                 // buffer for number conversion
    InputBuffer input_buffer[INPUT_STACK];  // stack of input buffers
    char word_buffer[BUFFER_SZ];            // buffer to collect words from input
    char pad[PAD_SZ];                       // buffer for temporary strings
} User;

extern User* user;

void user_init(void);
