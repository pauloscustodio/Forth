//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include <stdio.h>
#include <stdbool.h>

//-----------------------------------------------------------------------------
// vm size
//-----------------------------------------------------------------------------
#define MEM_SZ      (1024*1024)
#define STACK_CELLS 1024
#define MAX_WORDS   1024
#define BUFFER_SZ   1024
#define INPUT_STACK 16

#define CELL_SZ sizeof(int)
#define ALIGN(x) ((x + CELL_SZ - 1) & ~(CELL_SZ - 1))

//-----------------------------------------------------------------------------
// Input buffer
//-----------------------------------------------------------------------------
typedef struct Input {
    FILE* fp;                       // input stream, NULL for a string
    char buffer[BUFFER_SZ];         // current input line
    const char* p;                  // points to next character to be interpreted
    bool needs_close;               // need to close file handle at end of input
} Input;

//-----------------------------------------------------------------------------
// VM
//-----------------------------------------------------------------------------
typedef struct VM {
    int* ip;                        // instruction pointer
    int* xt_stack[STACK_CELLS];     // call stack of instruction pointers
    int xt_p;                       // call stack depth

    int stack[STACK_CELLS];         // data stack
    int sp;                         // stack pointer

    int rstack[STACK_CELLS];        // return stack
    int rp;                         // return stack pointer

    Input input[INPUT_STACK];       // input stack
    int input_p;                    // input stack depth

    int pending_xt;                 // xt waiting execution
    bool has_pending_xt;
    int continuation[2];            // save continuations
    char wordbuf[BUFFER_SZ];        // last word retrieved from input

    bool compiling;                 // STATE
    bool running;                   // set to FALSE to stop run() loop
} VM;

//-----------------------------------------------------------------------------
// declare xtWORDS
//-----------------------------------------------------------------------------
#define X(name, ident, immediate, code) \
    extern int xt##ident;
#include "words.def"
#undef X

extern VM vm;

