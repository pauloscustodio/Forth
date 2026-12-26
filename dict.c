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
#include "utils.h"
#include <string.h>

#if 0

static Word* dict[MAX_WORDS];
static int dict_p = 0;

Word* parse_create(int flags, CODE code) {
    int len;
    const char* name = input_get_word(BL,
                                      /*skip_leading=*/true, /*only_current=*/true, &len);
    if (len <= 0) {
        die("Missing word name");
    }
    return add_word(name, len, flags, code);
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

int get_dict_depth(void) {
    return dict_p;
}

void set_dict_depth(int count) {
    dict_p = count;
}
#endif
