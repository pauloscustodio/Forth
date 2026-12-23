//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "dict.h"
#include "forth.h"
#include "mem.h"
#include "tools.h"
#include <string.h>

#ifdef _MSC_VER
#define case_compare _stricmp
#else
#include <strings.h>
#define case_compare strcasecmp
#endif

#define MAX_WIDTH 80

static Word* dict[MAX_WORDS];
static int dict_p = 0;

int add_word(const char* name, bool immediate, CODE code) {
    if (dict_p >= MAX_WORDS) {
        die("Dictionary overflow");
    }
    int xt = dict_p++;                  // new slot in dict[]
    int name_size = (int)strlen(name) + 1;  // include null terminator
    char* alloc_name = alloc_bot(name_size);
    strcpy(alloc_name, name);
    Word* word = (Word*)alloc_bot(sizeof(Word));
    dict[xt] = word;                    // fill slot
    word->name = alloc_name;
    word->immediate = immediate;
    word->code = code;
    word->param = here();               // point at start of parameter field
    return xt;
}

int find_word(const char* name) {
    for (int i = dict_p - 1; i >= 0; i--) {
        if (case_compare(name, dict[i]->name) == 0) {
            return i;
        }
    }
    return -1;
}

void do_words(Word* word) {
    (void)word;
    int width = 0;
    for (int i = dict_p - 1; i >= 0; i--) {
        if (dict[i]->name[0] != '\0') {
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
