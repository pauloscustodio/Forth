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
#define F_IMMEDIATE 1
#define F_HIDDEN    2

//-----------------------------------------------------------------------------
// VM
//-----------------------------------------------------------------------------
typedef struct Word Word;

typedef void (*CODE)(Word* word);

struct Word {
    const char* name;
    bool immediate;
    bool hidden;
    bool smudge;
    bool assignable;
    int does;        // xt of the DOES> code
    CODE code;
    int param;
};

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

//-----------------------------------------------------------------------------
// declare primitives
//-----------------------------------------------------------------------------
void do_find(Word* word);
void do_tick(Word* word);
void do_bracket_tick(Word* word);
void do_to_body(Word* word);
void do_marker(Word* word);
void do_xmarker(Word* word);
void do_create(Word* word);
void do_variable(Word* word);
void do_xdovar(Word* word);
void do_buffer_colon(Word* word);
void do_constant(Word* word);
void do_2constant(Word* word);
void do_value(Word* word);
void do_2value(Word* word);
void do_xconst(Word* word);
void do_x2const(Word* word);
void do_to(Word* word);
void do_does(Word* word);
void do_xdoes_define(Word* word);
void do_xdoes_run(Word* word);
void do_postpone(Word* word);
void do_compile_comma(Word* word);
void do_bracket_compile(Word* word);
void do_defer(Word* word);
void do_xdefer(Word* word);
void do_defer_fetch(Word* word);
void do_defer_store(Word* word);
void do_action_of(Word* word);
void do_is(Word* word);
void do_abort(Word* word);
void docol(Word* word);
void do_exit(Word* word);
void do_execute(Word* word);
void do_branch(Word* word);
void do_0branch(Word* word);

void interpret_push(InterpretFrame frame);
InterpretFrame interpret_pop(void);
int interpret_depth(void);
void clear_interpret_stack(void);

extern VM vm;

