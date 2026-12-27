//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "compiler.h"
#include "forth.h"
#include "utils.h"

void f_colon(void) {
    if (CS_DEPTH() > 0) {
        die("Compiler nesting");
    }

    // TODO: clear locals

    // enter colon to stack
    ControlStackElem elem;
    elem.type = POS_COLON_START;
    elem.ptr = NULL; // ptr not used
    CS_PUSH(elem);

    // create a new word in the dictionary and change compile state
    Word* word = parse_create(false, fDOCOL);
    word->smudge = true;

    vm.user->state = STATE_COMPILE;
}

Word* f_colon_no_name(void) {
    if (CS_DEPTH() > 0) {
        die("Compiler nesting");
    }

    // TODO: clear locals

    // enter colon to stack
    ControlStackElem elem;
    elem.type = POS_COLON_START;
    elem.ptr = NULL; // ptr not used
    CS_PUSH(elem);

    // create a hidden word in the dictionary and change compile state
    Word* word = add_word("", 0, F_HIDDEN, fDOCOL);
    word->smudge = true;

    vm.user->state = STATE_COMPILE;
    return word;
}

void f_semicolon(void) {
    if (CS_DEPTH() != 1 || CS_PEEK(0).type != POS_COLON_START) {
        die("Compiler nesting");
    }

    CS_POP();
    comma(xtEXIT);

    // TODO: clear locals
    Word* last_word = latest();
    last_word->smudge = false;
    vm.user->state = STATE_INTERPRET;
}

void f_immediate(void) {
    Word* last_word = latest();
    last_word->immediate = true;
}
