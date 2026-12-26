//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "dict.h"
#include "input.h"
#include "mem.h"
#include "stack.h"
#include "strings.h"
#include <stdbool.h>

#if 0
void do_s_quote(Word* word) {
    (void)word;
    int len;
    const char* message = input_get_word('"', false, true, &len);
    if (user->state == STATE_COMPILE) {
        comma(xtXSLITERAL);
        comma(len);
        str_comma(message, len);
    }
    else {
        PUSH(mem_addr(message));
        PUSH(len);
    }
}
#endif

void do_xsliteral(Word* word) {
    (void)word;
    int len = *vm.ip++;
    char* message = (char*)vm.ip;
    vm.ip += ALIGN(len + 1, CELL_SZ) /
             CELL_SZ;  // allocation was aligned to CELL_SZ

    PUSH(mem_addr(message));
    PUSH(len);
}

