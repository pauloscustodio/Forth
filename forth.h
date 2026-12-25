//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

//-----------------------------------------------------------------------------
// vm size
//-----------------------------------------------------------------------------
typedef unsigned int uint;
typedef int64_t dint;
typedef uint64_t udint;
_Static_assert(sizeof(int) == 4, "int must be 4 bytes");
_Static_assert(sizeof(dint) == 8, "dint must be 8 bytes");

#define DINT_MIN INT64_MIN

#define MEM_SZ      (1024*1024)
#define STACK_CELLS 1024
#define MAX_WORDS   1024
#define BUFFER_SZ   1024
#define INPUT_STACK 64
#define NUMBER_SZ   256
#define PAD_SZ      256

#define CELL_SZ sizeof(int)
#define ALIGN(x) (((x) + CELL_SZ - 1) & ~(CELL_SZ - 1))

#define BL ' '
#define CR '\n'
#define F_FALSE 0
#define F_TRUE  -1
#define F_BOOL(b) ((b) ? F_TRUE : F_FALSE)
#define STATE_INTERPRET 0
#define STATE_COMPILE   1

//-----------------------------------------------------------------------------
// VM
//-----------------------------------------------------------------------------
typedef struct {
    int* ip;
    int input_depth;
} InterpretFrame;

typedef struct VM {
    int* ip;                        // instruction pointer

    int pending_xt;                 // xt waiting execution
    bool has_pending_xt;
    int continuation[2];            // save continuations
    const char* next_word;          // next word to execute

    InterpretFrame interpret_stack[INPUT_STACK];
    int interpret_depth;

    bool running;                   // set to FALSE to stop run() loop
    bool trace;                     // set to TRUE to trace execution
} VM;

//-----------------------------------------------------------------------------
// declare xtWORDS and their functions
//-----------------------------------------------------------------------------
typedef struct Word Word;
#define X(name, ident, flags, code) \
    extern int xt##ident; \
    void f##ident(Word* word);
#include "words.def"
#undef X

void interpret_push(InterpretFrame frame);
InterpretFrame interpret_pop(void);
int interpret_depth(void);
void clear_interpret_stack(void);

extern VM vm;

