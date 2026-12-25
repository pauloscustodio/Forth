//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "control.h"
#include "dict.h"
#include "double.h"
#include "forth.h"
#include "input.h"
#include "math.h"
#include "mem.h"
#include "output.h"
#include "stack.h"
#include "strings.h"
#include "tools.h"
#include "user.h"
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
#define X(name, ident, flags, code) \
    int xt##ident;
#include "words.def"
#undef X

//-----------------------------------------------------------------------------
// define primitives
//-----------------------------------------------------------------------------
void do_find(Word* word) {
    (void)word;
    int addr = pop();
    char* name = mem_ptr(addr) + 1;
    int len = (unsigned char)
              name[-1]; // length is stored in the first byte of the string
    int xt = find_word(name, len);
    if (xt < 0) {
        push(addr);
        push(0);
    }
    else {
        Word* found_word = get_word(xt);
        if (found_word->immediate) {
            push(xt);
            push(1);
        }
        else {
            push(xt);
            push(-1);
        }
    }
}

void do_tick(Word* word) {
    (void)word;
    int len;
    const char* name = input_get_word(BL,
                                      /*skip_leading=*/true, /*only_current=*/true, &len);
    if (len <= 0) {
        die("No word found");
    }
    int xt = find_word(name, len);
    if (xt < 0) {
        die("Undefined word: %.*s", len, name);
    }
    push(xt);
}

void do_bracket_tick(Word* word) {
    do_tick(word);
    comma(xtXLITERAL);
    comma(pop());
}

void do_to_body(Word* word) {
    (void)word;
    int xt = pop();
    Word* found_word = get_word(xt);
    push(found_word->param);
}

void do_marker(Word* word) {
    (void)word;
    int save_dict_p = get_dict_depth();
    int save_mem_bot = here();
    // TODO: save word lists
    parse_create(false, do_xmarker);
    comma(save_dict_p);
    comma(save_mem_bot);
}

void do_xmarker(Word* word) {
    int* param_ptr = (int*)mem_ptr(word->param);
    int save_dict_p = *param_ptr++;
    int save_mem_bot = *param_ptr++;
    set_dict_depth(save_dict_p);
    set_here(save_mem_bot);
}

void do_create(Word* word) {
    (void)word;
    parse_create(false, do_xdovar);
}

void do_variable(Word* word) {
    (void)word;
    parse_create(false, do_xdovar);
    comma(0); // allocate space for variable (1 cell)
}

void do_xdovar(Word* word) {
    push(word->param);
}

void do_buffer_colon(Word* word) {
    (void)word;
    int size = pop();
    parse_create(false, do_xdovar);
    alloc_bot(size);
}

static void create_constant(CODE code) {
    int value = pop();
    parse_create(false, code);
    comma(value);
}

static void create_2constant(CODE code) {
    dint value = dpop();
    parse_create(false, code);
    dcomma(value);
}

void do_constant(Word* word) {
    (void)word;
    create_constant(do_xconst);
}

void do_2constant(Word* word) {
    (void)word;
    create_2constant(do_x2const);
}

void do_value(Word* word) {
    (void)word;
    create_constant(do_xconst);
    get_last_word()->assignable = true;
}

void do_2value(Word* word) {
    (void)word;
    create_2constant(do_x2const);
    get_last_word()->assignable = true;
}

void do_xconst(Word* word) {
    push(fetch(word->param));
}

void do_x2const(Word* word) {
    dpush(dfetch(word->param));
}

void do_to(Word* word) {
    (void)word;
    int len;
    const char* name = input_get_word(BL,
                                      /*skip_leading=*/true, /*only_current=*/true, &len);
    if (len <= 0) {
        die("Missing word name");
    }

    // TODO: search locals

    int xt = find_word(name, len);
    if (xt < 0) {
        die("Undefined word: %.*s", len, name);
    }

    Word* found_word = get_word(xt);
    if (!found_word->assignable) {
        die("TO requires a VALUE or 2VALUE");
    }
    if (found_word->code == do_xconst) {
        // single cell value
        if (user->state == STATE_COMPILE) {
            comma(xtXLITERAL);
            comma(found_word->param);
            comma(xtSTORE);
        }
        else {
            store(found_word->param, pop());
        }
    }
    else if (found_word->code == do_x2const) {
        // double cell value
        if (user->state == STATE_COMPILE) {
            comma(xtXLITERAL);
            comma(found_word->param);
            comma(xtTWO_STORE);
        }
        else {
            dstore(found_word->param, dpop());
        }
    }
    else {
        die("TO requires a VALUE or 2VALUE");
    }
}

/*
: VAR CREATE , DOES> @ ;
10 VAR x
x .
*/

// called while VAR is being compiled
void do_does(Word* word) {
    (void)word;
    // TODO: clear locals
    comma(xtXDOES_DEFINE);                  // set this word as having DOES>
    // run code starts here: @ EXIT
}

// called while VAR is running, after CREATE and , have executed
void do_xdoes_define(Word* word) {
    (void)word;

    Word* defined_word = get_last_word();

    defined_word->does = mem_addr(vm.ip);   // run-time code starts here
    defined_word->code = fXDOES_RUN;

    vm.pending_xt = xtEXIT;
    vm.has_pending_xt = true;
}

// called when x executes
void do_xdoes_run(Word* word) {
    push(word->param);                      // push parameter field address
    xt_push(vm.ip);                         // enter a stack frame
    vm.ip = (int*)mem_ptr(word->does);      // jump to the DOES> code
}

void do_postpone(Word* word) {
    (void)word;
    int len;
    const char* name = input_get_word(BL,
                                      /*skip_leading=*/true, /*only_current=*/true, &len);
    if (len <= 0) {
        die("No word found");
    }

    int xt = find_word(name, len);
    if (xt < 0) {
        die("Undefined word: %.*s", len, name);
    }

    Word* found_word = get_word(xt);
    if (found_word->immediate) {
        // compile imediate words immediately
        comma(xt);
    }
    else {
        // make code to compile word later
        comma(xtXLITERAL);		// xt of word in stack
        comma(xt);
        comma(xtCOMMA);
    }
}

void do_compile_comma(Word* word) {
    (void)word;
    comma(xtCOMMA);
}

void do_bracket_compile(Word* word) {
    do_tick(word);
    int xt = pop();
    comma(xt);
}

void do_defer(Word* word) {
    (void)word;
    parse_create(0, do_xdefer);
    comma(xtABORT);
}

void do_xdefer(Word* word) {
    (void)word;
    int xt = fetch(word->param);
    push(xt);
    do_execute(word);
}

void do_defer_fetch(Word* word) {
    (void)word;
    int xt = pop();
    Word* found_word = get_word(xt);
    int defer_xt = fetch(found_word->param);
    push(defer_xt);
}

void do_defer_store(Word* word) {
    (void)word;
    int xt_self = pop();
    int xt_action = pop();
    Word* found_word = get_word(xt_self);
    store(found_word->param, xt_action);
}

void do_action_of(Word* word) {
    do_tick(word);
    int xt = pop();
    Word* found_word = get_word(xt);
    if (found_word->code != do_xdefer) {
        die("ACTION-OF requires a DEFER");
    }
    if (user->state == STATE_COMPILE) {
        comma(xtXLITERAL);
        comma(xt);
        comma(xtDEFER_FETCH);
    }
    else {
        int xt_action = fetch(found_word->param);
        push(xt_action);
    }
}

void do_is(Word* word) {
    do_tick(word);
    int xt = pop();
    Word* found_word = get_word(xt);
    if (found_word->code != do_xdefer) {
        die("ACTION-OF requires a DEFER");
    }
    if (user->state == STATE_COMPILE) {
        comma(xtXLITERAL);
        comma(xt);
        comma(xtDEFER_STORE);
    }
    else {
        int xt_action = pop();
        store(found_word->param, xt_action);
    }
}

void do_abort(Word* word) {
    (void)word;
    exit(EXIT_FAILURE);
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
        else if (vm.ip == NULL) {
            break; // no context to return to
        }
        else {
            xt = *vm.ip++;
        }

        Word* word = get_word(xt);
        if (vm.trace) {
            do_dot_s(word);
            printf(" %s\n", word->name);
        }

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
    clear_cs_stack();

    // clear input buffers
    clear_input();
    clear_interpret_stack();

    // reset STATE
    user->state = STATE_INTERPRET;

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
    frame.input_depth = get_input_depth() + 1;
    interpret_push(frame);
    input_push_str(str, len);

    vm.pending_xt = xtQUIT_NEXT;
    vm.has_pending_xt = true;
}

void do_quit_next(Word* word) {
    (void)word;
    int len;
    int min_depth = interpret_depth() > 0
                    ? vm.interpret_stack[interpret_depth() - 1].input_depth : 0;
    const char* next_word = input_get_word_to_depth(BL,
                            /*skip_leading=*/true, min_depth, &len);
    if (next_word == NULL) {
        if (interpret_depth() > 0) {
            input_pop();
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
        Word* found_word = get_word(xt);
        if (user->state == STATE_COMPILE && !found_word->immediate) {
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
            if (user->state == STATE_COMPILE) {
                comma(xtXLITERAL);
                comma(value & 0xFFFFFFFF);
                comma(xtXLITERAL);
                comma(value >> 32);
            }
            else {
                dpush(value);
            }
            vm.pending_xt = xtQUIT_NEXT;
            vm.has_pending_xt = true;
        }
        else if (end[0] == '\0') {
            // single number
            if (user->state == STATE_COMPILE) {
                comma(xtXLITERAL);
                comma(value & 0xFFFFFFFF);
            }
            else {
                push((int)value);
            }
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
#define X(name, ident, flags, code) \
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
#define X(name, ident, flags, code) \
    xt##ident = add_word(name, flags, f##ident);
#include "words.def"
#undef X

    // init input
    argc--;
    argv++;
    if (argc > 0 && strcmp(argv[0], "-t") == 0) {
        vm.trace = true;
        argc--;
        argv++;
    }

    if (argc >= 2 && strcmp(argv[0], "-e") == 0) {
        input_push_str(argv[1], (int)strlen(argv[1]));
        argc -= 2;
        argv += 2;
    }
    else if (argc > 0) {
        input_push_file(argv[0]);
        argc--;
        argv++;
    }
    else  {
        input_push_fh(stdin);
    }

    // execute QUIT
    vm.pending_xt = xtQUIT_NEXT;
    vm.has_pending_xt = true;
    run();
}

