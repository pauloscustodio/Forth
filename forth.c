//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "dict.h"
#include "double.h"
#include "forth.h"
#include "input.h"
#include "math.h"
#include "mem.h"
#include "output.h"
#include "stack.h"
#include "tools.h"
#include "user.h"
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
        else if (vm.ip == NULL) {
            break; // no context to return to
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
    if (xt_stack_depth() <= 0) {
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
void interpret_push(InterpretFrame frame) {
    if (vm.interpret_depth >= INPUT_STACK) {
        die("Interpret stack overflow");
    }

    vm.interpret_stack[vm.interpret_depth++] = frame;
}

InterpretFrame interpret_pop(void) {
    if (vm.interpret_depth <= 0) {
        die("Interpret stack underflow");
    }
    return vm.interpret_stack[--vm.interpret_depth];
}

int interpret_depth(void) {
    return vm.interpret_depth;
}

void clear_interpret_stack(void) {
    vm.interpret_depth = 0;
}

void do_quit(Word* word) {
    (void)word;

    // clear stacks
    clear_stack();
    clear_rstack();
    clear_xt_stack();

    // clear input buffers
    clear_input();
    clear_interpret_stack();

    // reset STATE
    vm.compiling = false;

    // start QUIT_NEXT continuation
    vm.pending_xt = xtQUIT_NEXT;
    vm.has_pending_xt = true;
}

void do_evaluate(Word* word) {
    (void)word;
    int len = pop();
    char* str = mem_ptr(pop());

    // push an interpreter frame
    InterpretFrame frame;
    frame.ip = vm.ip;
    interpret_push(frame);
    input_push_str(str, len);

    vm.pending_xt = xtQUIT_NEXT;
    vm.has_pending_xt = true;
}

void do_quit_next(Word* word) {
    (void)word;
    int len;
    const char* next_word = input_get_word(BL,
                                           /*skip_leading=*/true,
                                           /*only_current=*/false, &len);
    if (next_word == NULL) {
        if (interpret_depth() > 0) {
            InterpretFrame frame = interpret_pop();
            vm.ip = frame.ip;
            return;
        }

        vm.running = false;
    }
    else {
        vm.next_word = push_word(next_word, len);
        if (vm.next_word[0] == '\0') {
            vm.pending_xt = xtQUIT_NEXT;
            vm.has_pending_xt = true;
        }
        else {
            vm.pending_xt = xtINTERPRET_NEXT;
            vm.has_pending_xt = true;
        }
    }
}

void do_interpret_next(Word* word) {
    (void)word;

    // check for character constant
    if (vm.next_word[0] == '\'' &&
            vm.next_word[1] != '\0' &&
            vm.next_word[2] == '\'' &&
            vm.next_word[3] == '\0') {
        push((int)vm.next_word[1]);
        vm.pending_xt = xtQUIT_NEXT;
        vm.has_pending_xt = true;
        return;
    }

    // search dictionary
    int xt = find_word(vm.next_word, (int)strlen(vm.next_word));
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
        udint value = strtoull(vm.next_word, &end, user->base);
        if (end[0] == '.' && end[1] == '\0') {
            // double number
            dpush(value);
            vm.pending_xt = xtQUIT_NEXT;
            vm.has_pending_xt = true;
        }
        else if (end[0] == '\0') {
            // single number
            push((int)value);
            vm.pending_xt = xtQUIT_NEXT;
            vm.has_pending_xt = true;
        }
        else {
            die("Undefined word: %s", vm.next_word);
        }
        return;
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
    // define user variables
    user = (User*)alloc_bot(sizeof(User));
    user_init();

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
        input_push_str(argv[2], (int)strlen(argv[2]));
    }
    else {
        input_push_file(argv[1]);
    }

    // execute QUIT
    vm.pending_xt = xtQUIT_NEXT;
    vm.has_pending_xt = true;
    run();
}

