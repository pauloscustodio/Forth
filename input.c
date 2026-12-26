//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "dict.h"
#include "input.h"
#include "mem.h"
#include "stack.h"
#include "utils.h"
#include <ctype.h>
#include <string.h>

//-----------------------------------------------------------------------------
// parse the next word from the input stream, using the specified delimiter
//-----------------------------------------------------------------------------
#if 0
static const char* input_get_word_impl(char delimiter,
                                       bool skip_leading, bool only_current,
                                       int min_depth, int* len) {
    *len = 0;

    while (vm.user->input_depth > 0) {
        InputBuffer* ib = get_current_buffer();

        // skip spaces
        if ((delimiter == BL || skip_leading) &&
                ib->buffer[ib->pos] && isspace((unsigned char)ib->buffer[ib->pos])) {
            while (ib->buffer[ib->pos] && isspace((unsigned char)ib->buffer[ib->pos])) {
                ib->pos++;
            }
            continue;
        }

        // check for end of buffer
        if (ib->pos >= ib->size) {
            // no no more input in current buffer
            if (only_current) {
                return ib->buffer + ib->pos;
            }

            if (refill_buffer()) { // got next line
                continue;
            }

            if (vm.user->input_depth <= min_depth) {
                return NULL;
            }

            // no more input in current stream, pop it
            input_pop();
            continue;
        }

        // find word
        const char* q = ib->buffer + ib->pos;
        if (delimiter == BL) {
            while (*q && !isspace((unsigned char)*q)) {
                q++;
            }
        }
        else {
            while (*q && *q != delimiter) {
                q++;
            }
        }

        *len = (int)(q - (ib->buffer + ib->pos));
        const char* ret = ib->buffer + ib->pos;
        ib->pos += *len;
        if (ib->pos < ib->size) {
            ib->pos++;
        }
        return ret;
    }

    return NULL; // no more input
}

const char* input_get_word(char delimiter, bool skip_leading, bool only_current,
                           int* len) {
    return input_get_word_impl(delimiter, skip_leading, only_current, 0, len);
}

const char* input_get_word_to_depth(char delimiter, bool skip_leading,
                                    int min_depth, int* len) {
    return input_get_word_impl(delimiter, skip_leading, false, min_depth, len);
}

void do_word(Word* word) {
    (void)word;
    char delimiter = (char)POP();
    int len;
    const char* next_word = input_get_word(delimiter, true, true, &len);
    PUSH(mem_addr(add_word_buffer(next_word,
                                  len) - 1));  // address of counted-string
}

void do_parse(Word* word) {
    (void)word;
    char delimiter = (char)POP();
    int len;
    const char* next_word = input_get_word(delimiter, true, true, &len);
    PUSH(mem_addr(next_word));  // address of string
    PUSH(len);                  // length of string
}

void do_parse_name(Word* word) {
    (void)word;
    int len;
    const char* next_word = input_get_word(BL, true, true, &len);
    PUSH(mem_addr(next_word));  // address of string
    PUSH(len);                  // length of string
}

void do_char(Word* word) {
    (void)word;
    int len;
    const char* next_word = input_get_word(BL, true, true, &len);
    if (len < 1) {
        die("CHAR requires a word");
    }
    PUSH((int)next_word[0]);
}

#endif
#if 0
void do_bracket_char(Word* word) {
    do_char(word);
    comma(xtXLITERAL);
    comma(POP());
}
#endif

static int digit_value(char c, int base) {
    if (c >= '0' && c <= '9') {
        int value = c - '0';
        if (value < base) {
            return value;
        }
    }
    else if (c >= 'A' && c <= 'Z') {
        int value = 10 + (c - 'A');
        if (value < base) {
            return value;
        }
    }
    else if (c >= 'a' && c <= 'z') {
        int value = 10 + (c - 'a');
        if (value < base) {
            return value;
        }
    }
    return -1; // invalid digit
}

void do_to_number(Word* word) {
    (void)word;
    int len = POP();
    char* str = mem_ptr(POP());
    udint value = DPOP();
    int digit;
    while (len > 0) {
        digit = digit_value(*str, vm.user->base);
        if (digit < 0) {
            break;
        }
        value = value * vm.user->base + digit;
        str++;
        len--;
    }
    DPUSH(value);
    PUSH(mem_addr(str)); // address of first unparsed character
    PUSH(len);           // number of unparsed characters
}

#if 0
void do_to_in(Word* word) {
    (void)word;
    if (vm.user->input_depth == 0) {
        die("Input stack underflow");
    }
    InputBuffer* ib = get_current_buffer();
    PUSH(mem_addr(&ib->pos));
}

void do_nr_in(Word* word) {
    (void)word;
    if (vm.user->input_depth == 0) {
        die("Input stack underflow");
    }
    InputBuffer* ib = get_current_buffer();
    PUSH(mem_addr(&ib->size));
}

void do_source(Word* word) {
    (void)word;
    if (vm.user->input_depth == 0) {
        die("Input stack underflow");
    }
    InputBuffer* ib = get_current_buffer();
    PUSH(mem_addr(ib->buffer));
    PUSH(ib->size);
}

void do_source_id(Word* word) {
    (void)word;
    if (vm.user->input_depth == 0) {
        die("Input stack underflow");
    }
    InputBuffer* ib = get_current_buffer();
    if (ib->fp == NULL) {
        PUSH(-1);       // string input
    }
    else if (ib->fp == stdin) {
        PUSH(0);        // stdin input
    }
    else {
        PUSH(fileno(ib->fp)); // file input
    }
}
#endif

void do_refill(Word* word) {
    (void)word;
    if (refill_buffer()) { // got next line
        PUSH(F_TRUE);
    }
    else {
        PUSH(F_FALSE);      // no more input
    }
}

void do_accept(Word* word) {
    (void)word;
    int max_size = POP();
    char* buffer = mem_ptr(POP());
    if (fgets(buffer, max_size, stdin)) {
        int len = (int)strlen(buffer);
        while (len > 0 &&
                (buffer[len - 1] == '\n' || buffer[len - 1] == '\r')) {
            buffer[len - 1] = '\0'; // remove newline
            len--;
        }
        PUSH(len);
    }
    else {
        PUSH(0); // no input
    }
}

#if 0
void do_save_input(Word* word) {
    (void)word;
    InputBuffer* ib = get_current_buffer();

    // PUSH state
    DPUSH(ib->file_offset);
    PUSH(ib->pos);
    PUSH(ib->size);
    PUSH(vm.user->input_depth);
    PUSH(5);
}

void do_restore_input(Word* word) {
    (void)word;
    int count = POP();
    if (count < 0 || count > XT_DEPTH()) {
        die("Invalid RESTORE-INPUT state");
    }
    if (count != 5) {
        while (count-- > 0) {
            (void)POP();
        }
        PUSH(F_TRUE);
        return;
    }

    int input_p_state = POP();
    int size = POP();
    int pos = POP();
    dint file_offset = DPOP();

    if (input_p_state != vm.user->input_depth || vm.user->input_depth == 0) {
        PUSH(F_TRUE);
        return;
    }

    InputBuffer* ib = get_current_buffer();
    if (ib->fp != NULL && fileno(ib->fp) > 0) { // not for stdin
        if (fseek(ib->fp, (long)file_offset, SEEK_SET) != 0 ||
                !refill_buffer()) {
            PUSH(F_TRUE);
            return;
        }
    }

    ib->pos = pos;
    ib->size = size;
    PUSH(F_FALSE);
}

void do_open_paren(Word* word) {
    (void)word;
    while (true) {
        InputBuffer* ib = get_current_buffer();
        if (ib->pos >= ib->size) {
            if (!refill_buffer()) {
                break;
            }
            continue;
        }

        while (ib->pos < ib->size && ib->buffer[ib->pos] != ')') {
            ib->pos++;
        }

        if (ib->pos < ib->size && ib->buffer[ib->pos] == ')') {
            ib->pos++;  // skip ')'
            break;
        }
    }
}

void do_backslash(Word* word) {
    (void)word;
    // TODO: skip lines in blocks
    InputBuffer* ib = get_current_buffer();
    while (ib->pos < ib->size && ib->buffer[ib->pos] != '\n') {
        ib->pos++;
    }
}
#endif
