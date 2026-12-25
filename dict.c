//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "dict.h"
#include "forth.h"
#include "input.h"
#include "mem.h"
#include "stack.h"
#include "tools.h"
#include "user.h"
#include <string.h>

#define MAX_WIDTH 80

static Word* dict[MAX_WORDS];
static int dict_p = 0;

static int case_compare_n(const char* s1, const char* s2, int n) {
    for (int i = 0; i < n; ++i) {
        char c1 = s1[i];
        char c2 = s2[i];
        if (c1 == '\0' && c2 == '\0') {
            return 0;
        }
        if (c1 == '\0') {
            return -1;
        }
        if (c2 == '\0') {
            return 1;
        }
        if (c1 >= 'A' && c1 <= 'Z') {
            c1 += 'a' - 'A';
        }
        if (c2 >= 'A' && c2 <= 'Z') {
            c2 += 'a' - 'A';
        }
        if (c1 != c2) {
            return (int)(unsigned char)c1 - (int)(unsigned char)c2;
        }
    }
    return 0;
}

int add_word(const char* name, uint flags, CODE code) {
    if (dict_p >= MAX_WORDS) {
        die("Dictionary overflow");
    }
    int xt = dict_p++;                  // new slot in dict[]
    int name_size = (int)strlen(name) + 1;  // include null terminator
    char* alloc_name = alloc_bot(name_size);
    memcpy(alloc_name, name, name_size);
    Word* word = (Word*)alloc_bot(sizeof(Word));
    dict[xt] = word;                    // fill slot
    word->name = alloc_name;
    word->immediate = (flags & F_IMMEDIATE) != 0;
    word->hidden = (flags & F_HIDDEN) != 0;
    word->smudge = false;
    word->assignable = false;
    word->code = code;
    word->param = here();               // point at start of parameter field
    return xt;
}

int parse_create(uint flags, CODE code) {
    int len;
    const char* name = input_get_word(BL,
                                      /*skip_leading=*/true, /*only_current=*/true, &len);
    if (len <= 0) {
        die("Missing word name");
    }
    return add_word(push_word(name, len), flags, code);
}

int find_word(const char* name, int len) {
    if (len == 0) {
        return -1;
    }

    for (int i = dict_p - 1; i >= 0; i--) {
        if (!dict[i]->smudge &&
                !dict[i]->hidden &&
                (int)strlen(dict[i]->name) == len &&
                case_compare_n(name, dict[i]->name, len) == 0) {
            return i;
        }
    }
    return -1;
}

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
        Word* found_word = dict[xt];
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

void do_words(Word* word) {
    (void)word;
    int width = 0;
    for (int i = dict_p - 1; i >= 0; i--) {
        if (!dict[i]->hidden) {
            int len = (int)strlen(dict[i]->name);
            if (width + len + 1 > MAX_WIDTH) {
                printf("\n");
                width = 0;
            }
            printf("%s ", dict[i]->name);
            width += len + 1;
        }
    }
    printf("\n");
}

Word* get_word(int xt) {
    if (xt < 0 || xt >= dict_p) {
        die("Invalid xt %d", xt);
    }
    return dict[xt];
}

Word* get_last_word(void) {
    if (dict_p == 0) {
        die("No words in dictionary");
    }
    return dict[dict_p - 1];
}

int get_last_word_xt(void) {
    if (dict_p == 0) {
        die("No words in dictionary");
    }
    return dict_p - 1;
}

void do_marker(Word* word) {
    (void)word;
    int save_dict_p = dict_p;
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
    dict_p = save_dict_p;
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
