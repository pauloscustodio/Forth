//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "dict.h"
#include "forth.h"
#include "mem.h"
#include "tools.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//-----------------------------------------------------------------------------
// global VM instance
//-----------------------------------------------------------------------------
VM vm;

//-----------------------------------------------------------------------------
// define xtWORDS
//-----------------------------------------------------------------------------
#define X(name, ident, immediate, code) \
    int xt##ident;
#include "words.def"
#undef X

//-----------------------------------------------------------------------------
// stacks
//-----------------------------------------------------------------------------
void push(int n) {
    if (vm.sp >= STACK_CELLS) {
        die("Stack overflow");
    }
    vm.stack[vm.sp++] = n;
}

int pop() {
    if (vm.sp <= 0) {
        die("Stack underflow");
    }
    return vm.stack[--vm.sp];
}

void rpush(int n) {
    if (vm.rp >= STACK_CELLS) {
        die("Stack overflow");
    }
    vm.rstack[vm.rp++] = n;
}

int rpop() {
    if (vm.rp <= 0) {
        die("Stack underflow");
    }
    return vm.rstack[--vm.rp];
}

void xt_push(int* xt) {
    if (vm.xt_p >= STACK_CELLS) {
        die("Stack overflow");
    }
    vm.xt_stack[vm.xt_p++] = xt;
}

int* xt_pop() {
    if (vm.xt_p <= 0) {
        die("Stack underflow");
    }
    return vm.xt_stack[--vm.xt_p];
}

//-----------------------------------------------------------------------------
// input buffers
//-----------------------------------------------------------------------------
void input_push_fh(FILE* fp) {
    if (vm.input_p >= INPUT_STACK) {
        die("Input stack overflow");
    }
    Input* input = &vm.input[vm.input_p++];
    input->fp = fp;
    input->buffer[0] = '\0';
    input->p = input->buffer;
    input->needs_close = false;
}

void input_push_file(const char* filename) {
    if (vm.input_p >= INPUT_STACK) {
        die("Input stack overflow");
    }
    FILE* fp = fopen(filename, "r");
    if (fp == NULL) {
        die("Open file %s failed", filename);
    }
    Input* input = &vm.input[vm.input_p++];
    input->fp = fp;
    input->buffer[0] = '\0';
    input->p = input->buffer;
    input->needs_close = true;
}

void input_push_str(const char* str) {
    if (vm.input_p >= INPUT_STACK) {
        die("Input stack overflow");
    }
    if (strlen(str) + 1 > BUFFER_SZ) {
        die("Input buffer overflow");
    }
    Input* input = &vm.input[vm.input_p++];
    input->fp = NULL;
    strcpy(input->buffer, str);
    input->p = input->buffer;
    input->needs_close = false;
}

bool input_get_word(void) {
    while (vm.input_p > 0) {
        Input* input = &vm.input[vm.input_p - 1];

        // skip spaces
        if (*input->p && isspace((unsigned char)*input->p)) {
            while (*input->p && isspace((unsigned char)*input->p)) {
                input->p++;
            }
            continue;
        }

        // check for end of buffer
        if (*input->p == '\0') {
            if (input->fp != NULL &&
                    fgets(input->buffer, BUFFER_SZ, input->fp)
               ) { // got next line
                if (strlen(input->buffer) == BUFFER_SZ - 1) {
                    die("Input line too long");
                }
                input->p = input->buffer;
                continue;
            }

            // no input file handle or no more input
            if (input->needs_close) {
                fclose(input->fp);
            }
            vm.input_p--;
            continue;
        }

        // find word
        const char* q = input->p;
        while (*q && !isspace((unsigned char)*q)) {
            q++;
        }

        size_t len = q - input->p;
        if (len >= sizeof(vm.wordbuf)) {
            die("Word too long");
        }
        memcpy(vm.wordbuf, input->p, len);
        vm.wordbuf[len] = '\0';

        input->p = q;
        return true;
    }

    vm.wordbuf[0] = '\0';
    return false;
}

//-----------------------------------------------------------------------------
// execution
//-----------------------------------------------------------------------------
void run(void) {
    vm.running = true;
    while (vm.running) {
        int xt;
        if (vm.has_pending_xt) {
            xt = vm.pending_xt;
            vm.has_pending_xt = false;
        }
        else {
            xt = *vm.ip++;
        }

        Word* word = get_word(xt);
        word->code(word);
    }
}

void docol(Word* word) {
    xt_push(vm.ip);
    vm.ip = (int*)mem_ptr(word->param);
}

void do_exit(Word* word) {
    (void)word;
    if (vm.xt_p <= 0) {
        vm.running = false;
    }
    else {
        vm.ip = xt_pop();
    }
}

void do_execute(Word* word) {
    (void)word;
    vm.pending_xt = pop();
    vm.has_pending_xt = true;
}

void do_lit(Word* word) {
    (void)word;
    push(*vm.ip++);
}

void do_branch(Word* word) {
    (void)word;
    int offset = *vm.ip++;
    vm.ip += offset;
}

void do_0branch(Word* word) {
    (void)word;
    int offset = *vm.ip++;
    if (pop()) {
        vm.ip += offset;
    }
}

//-----------------------------------------------------------------------------
// main Forth loop
//-----------------------------------------------------------------------------
void do_quit(Word* word) {
    (void)word;
    // clear stacks
    vm.sp = vm.xt_p = vm.rp = 0;

    // start QUIT_NEXT continuation
    vm.pending_xt = xtQUIT_NEXT;
    vm.has_pending_xt = true;
}

void do_quit_next(Word* word) {
    (void)word;
    if (!input_get_word()) {
        vm.running = false;
    }
    else {
        vm.pending_xt = xtINTERPRET_NEXT;
        vm.has_pending_xt = true;
    }
}

void do_interpret_next(Word* word) {
    (void)word;
    // search dictionary
    int xt = find_word(vm.wordbuf);
    if (xt >= 0) {
        if (vm.compiling) {
            // compile
            comma(xt);
            vm.pending_xt = xtQUIT_NEXT;
            vm.has_pending_xt = true;
            return;
        }
        else {
            // create continuation to schedule execution
            vm.continuation[0] = xt;
            vm.continuation[1] = xtQUIT_NEXT;
            vm.ip = vm.continuation;
            return;
        }
    }
    else {
        // convert to number
        char* end = NULL;
        long value = strtol(vm.wordbuf, &end, 10);
        if (*end != '\0') {
            die("?%s", end);
        }
        push((int)value);
        vm.pending_xt = xtQUIT_NEXT;
        vm.has_pending_xt = true;
        return;
    }
}

//-----------------------------------------------------------------------------
// input/output
//-----------------------------------------------------------------------------
void print_stack(Word* word) {
    (void)word;
    for (int i = 0; i < vm.sp; i++) {
        printf("%d ", vm.stack[i]);
    }
}

void print_rstack(Word* word) {
    (void)word;
    printf("R:");
    for (int i = 0; i < vm.rp; i++) {
        printf("%d ", vm.rstack[i]);
    }
}

//-----------------------------------------------------------------------------
// define fWORDS
//-----------------------------------------------------------------------------
#define X(name, ident, immediate, code) \
    void f##ident(Word* word) { (void)word; code; }
#include "words.def"
#undef X

//-----------------------------------------------------------------------------
// main
//-----------------------------------------------------------------------------
int main(int argc, char* argv[]) {
    // create dictionary
#define X(name, ident, immediate, code) \
    xt##ident = add_word(name, immediate, f##ident);
#include "words.def"
#undef X

    // init input
    if (argc < 2) {
        input_push_fh(stdin);
    }
    else if (argc > 2 && strcmp(argv[1], "-e") == 0) {
        input_push_str(argv[2]);
    }
    else {
        input_push_file(argv[1]);
    }

    // execute QUIT
    vm.pending_xt = xtQUIT;
    vm.has_pending_xt = true;
    run();
}
