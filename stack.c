//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "forth.h"
#include "stack.h"
#include "tools.h"

// data stack
static int stack[STACK_CELLS];
static int sp = 0;

// return stack
static int rstack[STACK_CELLS];
static int rp = 0;

// xt stack
static int* xt_stack[STACK_CELLS];
static int xt_p = 0;

// control stack
static int cs_stack[STACK_CELLS];
static int cs_p = 0;

//-----------------------------------------------------------------------------
void push(int n) {
    if (sp >= STACK_CELLS) {
        die("Stack overflow");
    }
    stack[sp++] = n;
}

int pop(void) {
    if (sp <= 0) {
        die("Stack underflow");
    }
    return stack[--sp];
}

int peek(int depth) {
    if (depth < 0 || depth >= sp) {
        die("Stack underflow");
    }
    return stack[sp - depth - 1];
}

void roll(int depth) {
    if (depth < 0 || depth >= sp) {
        die("Stack underflow");
    }
    if (depth == 0) {
        ; // ignore
    }
    else {
        int idx = sp - 1 - depth;
        int value = stack[idx];
        for (int i = idx + 1; i < sp; ++i) {
            stack[i - 1] = stack[i];
        }
        stack[sp - 1] = value;
    }
}

int stack_depth(void) {
    return sp;
}

void clear_stack(void) {
    sp = 0;
}

//-----------------------------------------------------------------------------
static int cell_from_bits(uint32_t bits) {
    return bits <= INT32_MAX ? (int)bits : -1 - (int)(UINT32_MAX - bits);
}

static dint double_from_cells(int low, int high) {
    udint bits = ((udint)(uint32_t)high << 32) | (uint32_t)low;
    return bits <= INT64_MAX ? (dint)bits : -1 - (dint)(UINT64_MAX - bits);
}

void dpush(dint d) {
    udint bits = (udint)d;
    push(cell_from_bits((uint32_t)bits));
    push(cell_from_bits((uint32_t)(bits >> 32)));
}

dint dpop(void) {
    int high = pop();
    int low = pop();
    return double_from_cells(low, high);
}

dint dpeek(int depth) {
    if (depth < 0 || depth >= sp / 2) {
        die("Stack underflow");
    }
    int high = stack[sp - (depth * 2) - 1];
    int low = stack[sp - (depth * 2) - 2];
    return double_from_cells(low, high);
}

//-----------------------------------------------------------------------------
void rpush(int n) {
    if (rp >= STACK_CELLS) {
        die("Stack overflow");
    }
    rstack[rp++] = n;
}

int rpop(void) {
    if (rp <= 0) {
        die("Stack underflow");
    }
    return rstack[--rp];
}

int rpeek(int depth) {
    if (depth < 0 || depth >= rp) {
        die("Stack underflow");
    }
    return rstack[rp - depth - 1];
}

void rdpush(dint d) {
    udint bits = (udint)d;
    rpush(cell_from_bits((uint32_t)bits));
    rpush(cell_from_bits((uint32_t)(bits >> 32)));
}

dint rdpop(void) {
    int high = rpop();
    int low = rpop();
    return double_from_cells(low, high);
}

dint rdpeek(int depth) {
    if (depth < 0 || depth >= rp / 2) {
        die("Stack underflow");
    }
    int high = rstack[rp - (depth * 2) - 1];
    int low = rstack[rp - (depth * 2) - 2];
    return double_from_cells(low, high);
}

int rstack_depth(void) {
    return rp;
}

void clear_rstack(void) {
    rp = 0;
}

//-----------------------------------------------------------------------------
void xt_push(int* xt) {
    if (xt_p >= STACK_CELLS) {
        die("Stack overflow");
    }
    xt_stack[xt_p++] = xt;
}

int* xt_pop(void) {
    if (xt_p <= 0) {
        die("Stack underflow");
    }
    return xt_stack[--xt_p];
}

int* xt_peek(int depth) {
    if (depth < 0 || depth >= xt_p) {
        die("Stack underflow");
    }
    return xt_stack[xt_p - depth - 1];
}

int xt_stack_depth(void) {
    return xt_p;
}

void clear_xt_stack(void) {
    xt_p = 0;
}

//-----------------------------------------------------------------------------
void cs_push(int n) {
    if (cs_p >= STACK_CELLS) {
        die("Stack overflow");
    }
    cs_stack[cs_p++] = n;
}

int cs_pop(void) {
    if (cs_p <= 0) {
        die("Stack underflow");
    }
    return cs_stack[--cs_p];
}

int cs_peek(int depth) {
    if (depth < 0 || depth >= cs_p) {
        die("Stack underflow");
    }
    return cs_stack[cs_p - depth - 1];
}

int cs_stack_depth(void) {
    return cs_p;
}

void clear_cs_stack(void) {
    cs_p = 0;
}

//-----------------------------------------------------------------------------
void do_dot_s(Word* word) {
    (void)word;
    printf("( ");
    for (int i = 0; i < sp; i++) {
        printf("%d ", stack[i]);
    }
    printf(")");
}

void do_dot_rs(Word* word) {
    (void)word;
    printf("(R: ");
    for (int i = 0; i < rp; i++) {
        printf("%d ", rstack[i]);
    }
    printf(")");
}

