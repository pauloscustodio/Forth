//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "control.h"
#include "forth.h"
#include "input.h"
#include "mem.h"
#include "stack.h"
#include "tools.h"
#include "user.h"

void do_colon(Word* word) {
    (void)word;
    if (cs_stack_depth() > 0) {
        die("Compiler nesting");
    }

    // TODO: clear locals
    cs_push(POS_COLON_START);
    cs_push(0);     // address not used

    // create a new word in the dictionary and change compile state
    int xt = parse_create(false, fDOCOL);
    Word* last_word = get_word(xt);
    last_word->smudge = true;

    user->state = STATE_COMPILE;
}

void do_colon_no_name(Word* word) {
    (void)word;
    if (cs_stack_depth() > 0) {
        die("Compiler nesting");
    }

    // TODO: clear locals
    cs_push(POS_COLON_START);
    cs_push(0);     // address not used

    // create a new word in the dictionary and change compile state
    int xt = add_word(push_word("", 0), F_HIDDEN, fDOCOL);
    get_word(xt)->smudge = true;
    push(xt);

    user->state = STATE_COMPILE;
}

void do_semicolon(Word* word) {
    (void)word;
    if (cs_stack_depth() != 2 || cs_peek(1) != POS_COLON_START) {
        die("Compiler nesting");
    }

    cs_pop();
    cs_pop();

    comma(xtEXIT);

    // TODO: clear locals
    Word* last_word = get_last_word();
    last_word->smudge = false;
    user->state = STATE_INTERPRET;
}

void do_immediate(Word* word) {
    (void)word;
    Word* last_word = get_last_word();
    last_word->immediate = true;
}
