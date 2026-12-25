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

int get_dict_depth(void) {
    return dict_p;
}

void set_dict_depth(int count) {
    dict_p = count;
}
