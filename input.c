//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "dict.h"
#include "input.h"
#include "mem.h"
#include "stack.h"
#include "tools.h"
#include "user.h"
#include <ctype.h>
#include <string.h>

// input buffers split in user area for Forth-addressable data and
// here for C-structures
typedef struct InputStream {
    FILE* fp;                       // input stream, NULL for a string
    bool needs_close;               // need to close file handle at end of input
} InputStream;

static InputStream input_stream[INPUT_STACK];  // input stack
static int input_p = 0;             // input stack depth

static int wordbuf_pos = 0;         // position in word_buffer

//-----------------------------------------------------------------------------
// push a word to the word-buffer
//-----------------------------------------------------------------------------
const char* push_word(const char* word, int len) {
    if (len < 0 || len > 255 || (size_t)len + 2 > BUFFER_SZ) {
        die("Word too long: %s", word);
    }
    if (wordbuf_pos + len + 2 > BUFFER_SZ) {
        wordbuf_pos = 0; // reset to start of buffer
    }

    char* buf = user->word_buffer + wordbuf_pos;
    buf[0] = (unsigned char)len; // store length as first byte
    memcpy(buf + 1, word, len);
    buf[len + 1] = '\0'; // null terminator

    wordbuf_pos += len + 2;
    return buf + 1;     // address of string (skip length byte)
}

//-----------------------------------------------------------------------------
// push a new input stream onto the input stack
//-----------------------------------------------------------------------------
static void alloc_buffer(void) {
    if (input_p >= INPUT_STACK) {
        die("Input stack overflow");
    }
    InputStream* is = &input_stream[input_p];
    InputBuffer* ib = &user->input_buffer[input_p];
    input_p++;

    is->fp = NULL;
    is->needs_close = false;
    ib->buffer[0] = '\0';
    ib->size = 0;
    ib->pos = 0;
}

static void free_buffer(void) {
    if (input_p <= 0) {
        die("Input stack underflow");
    }

    InputStream* is = &input_stream[input_p - 1];
    if (is->needs_close && is->fp != NULL) {
        fclose(is->fp);
    }
    input_p--;
}

static InputBuffer* get_current_buffer(void) {
    if (input_p <= 0) {
        die("Input stack underflow");
    }
    return &user->input_buffer[input_p - 1];
}

static InputStream* get_current_stream(void) {
    if (input_p <= 0) {
        die("Input stack underflow");
    }
    return &input_stream[input_p - 1];
}

void clear_input(void) {
    while (input_p > 0) {
        free_buffer();
    }
}

void input_push_fh(FILE* fp) {
    if (input_p >= INPUT_STACK) {
        die("Input stack overflow");
    }

    alloc_buffer();
    InputStream* is = get_current_stream();
    is->fp = fp;
    is->needs_close = false;
}

void input_push_file(const char* filename) {
    if (input_p >= INPUT_STACK) {
        die("Input stack overflow");
    }

    FILE* fp = fopen(filename, "r");
    if (fp == NULL) {
        die("Open file %s failed", filename);
    }

    alloc_buffer();
    InputStream* is = get_current_stream();
    is->fp = fp;
    is->needs_close = true;
}

void input_push_str(const char* str) {
    if (input_p >= INPUT_STACK) {
        die("Input stack overflow");
    }

    if (strlen(str) + 1 > BUFFER_SZ) {
        die("Input buffer overflow");
    }

    alloc_buffer();
    InputBuffer* ib = get_current_buffer();
    strcpy(ib->buffer, str);
    ib->pos = 0;
    ib->size = (int)strlen(str);
}

//-----------------------------------------------------------------------------
// parse the next word from the input stream, using the specified delimiter
//-----------------------------------------------------------------------------
const char* input_get_word(char delimiter,
                           bool skip_leading, bool only_current,
                           int* len
                          ) {
    *len = 0;

    while (input_p > 0) {
        InputStream* is = get_current_stream();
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

            if (is->fp != NULL &&
                    fgets(ib->buffer, BUFFER_SZ, is->fp)
               ) { // got next line
                if (strlen(ib->buffer) == BUFFER_SZ - 1) {
                    die("Input line too long");
                }
                ib->pos = 0;
                ib->size = (int)strlen(ib->buffer);
                continue;
            }

            // no more input in current stream, pop it
            free_buffer();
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
        ib->pos += *len + 1;
        return ret;
    }

    return NULL; // no more input
}

void do_word(Word* word) {
    (void)word;
    char delimiter = (char)pop();
    int len;
    const char* next_word = input_get_word(delimiter, true, true, &len);
    push(mem_addr(push_word(next_word, len) - 1));  // address of counted-string
}

void do_parse(Word* word) {
    (void)word;
    char delimiter = (char)pop();
    int len;
    const char* next_word = input_get_word(delimiter, true, true, &len);
    push(mem_addr(next_word));  // address of string
    push(len);                  // length of string
}

void do_parse_name(Word* word) {
    (void)word;
    int len;
    const char* next_word = input_get_word(BL, true, true, &len);
    push(mem_addr(next_word));  // address of string
    push(len);                  // length of string
}

void do_char(Word* word) {
    (void)word;
    int len;
    const char* next_word = input_get_word(BL, true, true, &len);
    if (len < 1) {
        die("CHAR requires a word");
    }
    push((int)next_word[0]);
}

void do_bracket_char(Word* word) {
    do_char(word);
    comma(xtXLITERAL);
    comma(pop());
}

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
    int len = pop();
    char* str = mem_ptr(pop());
    udint value = dpop();
    int digit;
    while (len > 0) {
        digit = digit_value(*str, user->base);
        if (digit < 0) {
            break;
        }
        value = value * user->base + digit;
        str++;
        len--;
    }
    dpush(value);
    push(mem_addr(str)); // address of first unparsed character
    push(len);           // number of unparsed characters
}
