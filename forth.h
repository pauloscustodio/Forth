//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2027
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "block.h"
#include "files.h"
#include "locals.h"
#include "types.h"
#include "utstring.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

//-----------------------------------------------------------------------------
// constants
//-----------------------------------------------------------------------------
#define DINT_MIN INT64_MIN

#define MEM_SZ          (1024*1024)
#define BUFFER_SZ       1024
#define WORDBUF_SZ      (4*1024)
#define INPUT_STACK     16
#define NUMBER_SZ       256
#define PAD_SZ          256
#define MAX_WIDTH       80
#define MAX_CSTRING_SZ  255

#define BL ' '
#define CR '\n'

#define F_FALSE 0
#define F_TRUE  -1
#define F_BOOL(b) ((b) ? F_TRUE : F_FALSE)

#define STATE_INTERPRET 0
#define STATE_COMPILE   1

#define F_IMMEDIATE 1
#define F_HIDDEN    2

#define PRECISION       7
#define MAX_PRECISION   15

//-----------------------------------------------------------------------------
// error codes
//-----------------------------------------------------------------------------
enum {
#define X(code, id, message) Error##id = code,
#include "errors.def"
#undef X
};

//-----------------------------------------------------------------------------
// VM
//-----------------------------------------------------------------------------

// stacks
typedef struct IntStack {
    int* data;
    int size;
    int capacity;
} IntStack;

typedef struct FloatStack {
    double* data;
    int size;
    int capacity;
} FloatStack;

typedef struct PtrStack {
    void** data;
    int size;
    int capacity;
} PtrStack;

// control stack entries
typedef enum {
    POS_NONE = 0,

    POS_COLON_START, POS_BEGIN_START, POS_DO_START, POS_CASE_START,

    POS_BEGIN_BACK, POS_DO_BACK,

    POS_IF_FWD, POS_ELSE_FWD, POS_WHILE_FWD,
    POS_DO_FWD, POS_LEAVE_FWD,
    POS_OF_FWD, POS_ENDOF_FWD,
} ControlStackEntryType;

typedef struct ControlStackElem {
    ControlStackEntryType type;     // control structure type
    int* ptr;                       // pointer to jump to
} ControlStackElem;

typedef struct ControlStack {
    ControlStackElem* data;
    int size;
    int capacity;
} ControlStack;

// interpret stack entries
typedef struct InterpretStackElem {
    int input_depth;                // input depth at the time of interpret
    int* ip;                        // ip to jump to after the current interpret frame
    int next_blk;                   // next block to load after the current interpret frame
    int last_blk;                   // last block to load after the current interpret frame
} InterpretStackElem;

typedef struct InterpretStack {
    InterpretStackElem* data;
    int size;
    int capacity;
} InterpretStack;

// exception stack entries
typedef struct ExceptStackElem {
    int* ip;                        // ip to jump to after the current catch frame
    int data_stack_depth;           // data stack depth at the time of catch
    int float_stack_depth;          // float stack depth at the time of catch
    int return_stack_depth;         // return stack depth at the time of catch
    int xt_stack_depth;             // xt stack depth at the time of catch
    int control_stack_depth;        // control stack depth at the time of catch
    int interpret_stack_depth;      // interpret stack depth at the time of catch
    int locals_depth;               // locals stack depth at the time of catch
    int locals_frame;               // locals frame at the time of catch
    int input_depth;                // input depth at the time of catch
} ExceptStackElem;

typedef struct ExceptStack {
    ExceptStackElem* data;
    int size;
    int capacity;
} ExceptStack;

// input buffers
typedef struct InputBuffer {
    char buffer[BUFFER_SZ];         // buffer for input line
    const char* source;             // SOURCE buffer address
    int size;                       // number of characters in buffer
    int pos;                        // current position in buffer
    int blk;                        // BLK if reading from a block, 0 otherwise
    int file_id;                    // read via files_xxx() interface
    FILE* fp;                       // input stream, NULL for a string
    bool needs_close;               // need to close file handle
    dint file_offset;               // file offset of last string read
} InputBuffer;

// user variables
typedef struct User {
    char pad[PAD_SZ];               // buffer for temporary strings
    char number_buffer[NUMBER_SZ];  // buffer for number conversion
    int number_buffer_pos;          // position in number_buffer
    char wordbuf[WORDBUF_SZ];       // buffer for WORD and S"
    int wordbuf_pos;                // position in word_buffer
    InputBuffer input_buffer[INPUT_STACK];  // stack of input buffers
    int input_depth;                // depth of input buffers
    Blocks blocks;                  // block buffers
    int base;                       // BASE
    int state;                      // STATE
    int dpl;                        // DPL
    int span;                       // SPAN
    int trace;                      // TRACE
    int scr;                        // SCR
} User;

// dictionary word
typedef struct Word Word;

typedef void (*CODE)(Word* word);   // function to execute a word

// word is allocated in mem, mem_addr(Word*) is the XT
struct Word {
    const char* name;               // allocated in mem
    Word* next, * prev;             // linked list of words
    bool immediate;                 // word is immediate
    bool hidden;                    // word is hidden
    bool smudge;                    // word is smudged (incomplete)
    bool assignable;                // distinguish VALUE and CONSTANT
    int does;                       // xt of the DOES> code
    CODE code;                      // primitive to execute the word
    int param;                      // address of the parameter field in mem
};

typedef struct VM {
    // stacks
    IntStack data_stack;            // stack of integers
    FloatStack float_stack;         // stack of floating point numbers
    IntStack return_stack;          // stack of return addresses (>R and R>)
    PtrStack xt_stack;              // stack of execution tokens (xt)
    ControlStack control_stack;     // stack of control structures
    InterpretStack interpret_stack; // stack of interpret frames
    ExceptStack except_stack;       // exception stack for CATCH and THROW
    Locals locals;                  // local variables stack

    // user variables
    User* user;

    // memory
    char* mem;
    int mem_bot;                    // bottom of memory; dictionary grows up
    int mem_top;                    // top of memory; heap grows down

    // dictionary
    Word* words;

    // files
    Files files;                    // list of open files
    IncludedFiles included_files;   // list of included files

    int* ip;                        // instruction pointer
    UT_string* error_message;       // error message from ABORT
    int pending_xt;                 // xt waiting execution, 0 for none
    int interpret_continuation[1];  // continuation for INTERPRET_NEXT
    int catch_continuation[1];      // continuation for CATCH
    const char* next_word;          // next word to execute
    int next_word_len;              // length of next word

    bool running;                   // set to FALSE to stop f_run() loop

    int precision;                  // number of digits after decimal point for F. and F.
} VM;

//-----------------------------------------------------------------------------
// stacks
//-----------------------------------------------------------------------------
void int_stack_clear(IntStack* stack);
void int_stack_push(IntStack* stack, int elem);
int int_stack_pop(IntStack* stack);
int int_stack_peek(IntStack* stack, int depth);
void int_stack_dpush(IntStack* stack, dint elem);
dint int_stack_dpop(IntStack* stack);
dint int_stack_dpeek(IntStack* stack, int depth);
void int_stack_roll(IntStack* stack, int depth);
int int_stack_depth(IntStack* stack);
void int_stack_print(IntStack* stack, const char* name);

#define PUSH(n) int_stack_push(&vm.data_stack, (n))
#define POP() int_stack_pop(&vm.data_stack)
#define PEEK(depth) int_stack_peek(&vm.data_stack, (depth))
#define DPUSH(d) int_stack_dpush(&vm.data_stack, (d))
#define DPOP() int_stack_dpop(&vm.data_stack)
#define DPEEK(depth) int_stack_dpeek(&vm.data_stack, (depth))
#define ROLL(depth) int_stack_roll(&vm.data_stack, (depth))
#define DEPTH() int_stack_depth(&vm.data_stack)

void float_stack_clear(FloatStack* stack);
void float_stack_push(FloatStack* stack, double elem);
double float_stack_pop(FloatStack* stack);
double float_stack_peek(FloatStack* stack, int depth);
void float_stack_roll(FloatStack* stack, int depth);
int float_stack_depth(FloatStack* stack);
void float_stack_print(FloatStack* stack, const char* name);

#define F_PUSH(n) float_stack_push(&vm.float_stack, (n))
#define F_POP() float_stack_pop(&vm.float_stack)
#define F_PEEK(depth) float_stack_peek(&vm.float_stack, (depth))
#define F_ROLL(depth) float_stack_roll(&vm.float_stack, (depth))
#define F_DEPTH() float_stack_depth(&vm.float_stack)

#define R_PUSH(n) int_stack_push(&vm.return_stack, (n))
#define R_POP() int_stack_pop(&vm.return_stack)
#define R_PEEK(depth) int_stack_peek(&vm.return_stack, (depth))
#define R_DPUSH(d) int_stack_dpush(&vm.return_stack, (d))
#define R_DPOP() int_stack_dpop(&vm.return_stack)
#define R_DPEEK(depth) int_stack_dpeek(&vm.return_stack, (depth))
#define R_ROLL(depth) int_stack_roll(&vm.return_stack, (depth))
#define R_DEPTH() int_stack_depth(&vm.return_stack)

void ptr_stack_clear(PtrStack* stack);
void ptr_stack_push(PtrStack* stack, void* elem);
void* ptr_stack_pop(PtrStack* stack);
void* ptr_stack_peek(PtrStack* stack, int depth);
int ptr_stack_depth(PtrStack* stack);
void ptr_stack_print(PtrStack* stack, const char* name);

#define XT_PUSH(n) ptr_stack_push(&vm.xt_stack, (n))
#define XT_POP() ((int*)ptr_stack_pop(&vm.xt_stack))
#define XT_PEEK(depth) ((int*)ptr_stack_peek(&vm.xt_stack, (depth)))
#define XT_ROLL(depth) ptr_stack_roll(&vm.xt_stack, (depth))
#define XT_DEPTH() ptr_stack_depth(&vm.xt_stack)

void control_stack_clear(ControlStack* stack);
void control_stack_push(ControlStack* stack, ControlStackElem elem);
ControlStackElem control_stack_pop(ControlStack* stack);
ControlStackElem control_stack_peek(ControlStack* stack, int depth);
int control_stack_depth(ControlStack* stack);

#define CS_PUSH(n) control_stack_push(&vm.control_stack, (n))
#define CS_POP() control_stack_pop(&vm.control_stack)
#define CS_PEEK(depth) control_stack_peek(&vm.control_stack, (depth))
#define CS_DEPTH() control_stack_depth(&vm.control_stack)

void interpret_stack_clear(InterpretStack* stack);
void interpret_stack_push(InterpretStack* stack, InterpretStackElem elem);
InterpretStackElem interpret_stack_pop(InterpretStack* stack);
InterpretStackElem interpret_stack_peek(InterpretStack* stack, int depth);
int interpret_stack_depth(InterpretStack* stack);

#define IS_PUSH(n) interpret_stack_push(&vm.interpret_stack, (n))
#define IS_POP() interpret_stack_pop(&vm.interpret_stack)
#define IS_PEEK(depth) interpret_stack_peek(&vm.interpret_stack, (depth))
#define IS_DEPTH() interpret_stack_depth(&vm.interpret_stack)

void except_stack_clear(ExceptStack* stack);
void except_stack_push(ExceptStack* stack, ExceptStackElem elem);
ExceptStackElem except_stack_pop(ExceptStack* stack);
ExceptStackElem except_stack_peek(ExceptStack* stack, int depth);
int except_stack_depth(ExceptStack* stack);

#define ES_PUSH(n) except_stack_push(&vm.except_stack, (n))
#define ES_POP() except_stack_pop(&vm.except_stack)
#define ES_PEEK(depth) except_stack_peek(&vm.except_stack, (depth))
#define ES_DEPTH() except_stack_depth(&vm.except_stack)

//-----------------------------------------------------------------------------
// memory
//-----------------------------------------------------------------------------
void* mem_ptr(int addr);
int mem_addr(const void* p);
void* alloc_bot(int size, int align);
void* alloc_top(int size, int align);
int fetch(int addr);
dint dfetch(int addr);
void store(int addr, int n);
void dstore(int addr, dint n);
void plus_store(int addr, int n);
int c_fetch(int addr);
void c_store(int addr, int c);
void fill(int addr, int n, int size);
void fstore(int addr, double n);
double ffetch(int addr);
void erase(int addr, int size);
void move(int src, int dst, int size);
void comma(int n);
void dcomma(dint n);
void c_comma(int c);
void f_comma(double n);
char* str_comma(const char* str, int len);
int here(void);
void set_here(int addr);
void align(void);
void falign(void);
void allot(int size);
int unused(void);

//-----------------------------------------------------------------------------
// dictionary
//-----------------------------------------------------------------------------
Word* add_word(const char* name, int len, int flags, CODE code);
Word* find_word(const char* name, int len);
Word* parse_create(int flags, CODE code);
Word* latest(void);
int word_xt(Word* word);

//-----------------------------------------------------------------------------
// WORD buffer
//-----------------------------------------------------------------------------

// return pointer to zero-terminated string in wordbuf
char* add_stringz(const char* str, int len);

// returns pointer to counted string in wordbuf
char* add_counted_str(const char* word, int len);

// return pointer to new string transient area
char* add_transient_string(const char* str, int len);

//-----------------------------------------------------------------------------
// Number buffer
//-----------------------------------------------------------------------------
void numout_start(void);
void numout_add_char(int c);
void numout_add_digit(int digit);
void numout_add_sign(int sign);
void numout_add_string(const char* str, int len);
void numout_convert_digit(udint* n, int base);
void numout_convert_all_digits(udint* n, int base);
const char* numout_finish(int* len);

void print_number_space(dint n);
void print_unsigned_number_space(udint n);
void print_number_width(dint n, int width);
void print_unsigned_number_width(udint n, int width);
void print_number_fixed(double n);
void print_number_engineering(double n);
void print_number_scientific(double n);

//-----------------------------------------------------------------------------
// Input buffers
//-----------------------------------------------------------------------------
void clear_input(void);
void input_push_fh(FILE* fp);
void input_push_file(const char* filename);
void input_push_str(const char* str, int len);
void input_push_blk(int blk);
void input_push_file_id(int file_id);
void input_pop(void);
bool refill_buffer(void);
void f_evaluate(const char* str, int len);
void f_load(int blk);
void f_thru(int blk1, int blk2);

// return empty string at the end of the current line
const char* parse_word(char delimiter, int* len);

// scan input up to given depth, return NULL if no more input
const char* parse_word_to_depth(char delimiter, int min_depth, int* len);

// scan for a backslash-escaped string, return NULL if no more input
const char* parse_backslash_escaped_string(int* len);

//-----------------------------------------------------------------------------
// Number parsing
//-----------------------------------------------------------------------------
bool parse_number(const char* str, int len, bool* is_double, dint* value);
bool parse_float(const char* str, int len, bool needs_exp, double* value);
void f_number_q(void);
void f_number(void);
void f_to_number(void);
void f_convert(void);
void f_to_float(void);

//-----------------------------------------------------------------------------
// environment queries
//-----------------------------------------------------------------------------
void f_environment_q(const char* str, int len);

//-----------------------------------------------------------------------------
// Exceptions
//-----------------------------------------------------------------------------
void error(int ec, const char* arg_fmt, ...);
void f_throw(int ec);
void f_catch(int xt);
void f_abort(int ec, const char* fmt, ...);

//-----------------------------------------------------------------------------
// main Forth interpreter loop
//-----------------------------------------------------------------------------
void f_run(void);
void f_enter_func(int called_ip);
void f_leave_func(void);

//-----------------------------------------------------------------------------
// declare xtWORDS and their functions
//-----------------------------------------------------------------------------
typedef struct Word Word;
#define X(name, ident, flags) \
    extern int xt##ident; \
    void f##ident(Word* word);
#include "words.def"
#undef X

extern VM vm;

