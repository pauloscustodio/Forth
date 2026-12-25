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
    dint file_offset;               // file offset of last string read
} InputStream;

static InputStream input_stream[INPUT_STACK];  // input stack
static int input_depth = 0;         // input stack depth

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
int get_input_depth(void) {
    return input_depth;
}

static void alloc_buffer(void) {
    if (input_depth >= INPUT_STACK) {
        die("Input stack overflow");
    }
    InputStream* is = &input_stream[input_depth];
    InputBuffer* ib = &user->input_buffer[input_depth];
    input_depth++;

    is->fp = NULL;
    is->needs_close = false;
    is->file_offset = 0;
    ib->buffer[0] = '\0';
    ib->size = 0;
    ib->pos = 0;
}

void input_pop(void) {
    if (input_depth <= 0) {
        die("Input stack underflow");
    }

    InputStream* is = &input_stream[input_depth - 1];
    if (is->needs_close && is->fp != NULL) {
        fclose(is->fp);
    }
    input_depth--;
}

static InputBuffer* get_current_buffer(void) {
    if (input_depth <= 0) {
        die("Input stack underflow");
    }
    return &user->input_buffer[input_depth - 1];
}

static InputStream* get_current_stream(void) {
    if (input_depth <= 0) {
        die("Input stack underflow");
    }
    return &input_stream[input_depth - 1];
}

void clear_input(void) {
    while (input_depth > 0) {
        input_pop();
    }
}

void input_push_fh(FILE* fp) {
    if (input_depth >= INPUT_STACK) {
        die("Input stack overflow");
    }

    alloc_buffer();
    InputStream* is = get_current_stream();
    is->fp = fp;
    is->needs_close = false;
}

void input_push_file(const char* filename) {
    if (input_depth >= INPUT_STACK) {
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

void input_push_str(const char* str, int len) {
    if (input_depth >= INPUT_STACK) {
        die("Input stack overflow");
    }

    if (len + 1 > BUFFER_SZ) {
        die("Input buffer overflow");
    }

    alloc_buffer();
    InputBuffer* ib = get_current_buffer();
    strncpy(ib->buffer, str, len);
    ib->buffer[len] = '\0';
    ib->pos = 0;
    ib->size = len;
}

// read the next line from the current input stream into the current input buffer
bool refill_buffer(void) {
    InputStream* is = get_current_stream();
    InputBuffer* ib = get_current_buffer();
    if (is->fp == NULL) {
        return false; // no more input or reading string
    }

    // collect file offset before reading the next line
    if (is->fp != NULL && fileno(is->fp) > 0) { // not for stdin
        is->file_offset = ftell(is->fp);
    }

    if (fgets(ib->buffer, BUFFER_SZ, is->fp) == NULL) {
        ib->pos = 0;
        ib->size = 0;
        return false; // no more input
    }

    if (strlen(ib->buffer) == BUFFER_SZ - 1) {
        die("Input line too long");
    }

    ib->pos = 0;
    ib->size = (int)strlen(ib->buffer);
    return true;
}

//-----------------------------------------------------------------------------
// parse the next word from the input stream, using the specified delimiter
//-----------------------------------------------------------------------------
static const char* input_get_word_impl(char delimiter,
                                       bool skip_leading, bool only_current,
                                       int min_depth, int* len) {
    *len = 0;

    while (input_depth > 0) {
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

            if (input_depth <= min_depth) {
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

void do_to_in(Word* word) {
    (void)word;
    if (input_depth == 0) {
        die("Input stack underflow");
    }
    InputBuffer* ib = get_current_buffer();
    push(mem_addr(&ib->pos));
}

void do_nr_in(Word* word) {
    (void)word;
    if (input_depth == 0) {
        die("Input stack underflow");
    }
    InputBuffer* ib = get_current_buffer();
    push(mem_addr(&ib->size));
}

void do_source(Word* word) {
    (void)word;
    if (input_depth == 0) {
        die("Input stack underflow");
    }
    InputBuffer* ib = get_current_buffer();
    push(mem_addr(ib->buffer));
    push(ib->size);
}

void do_source_id(Word* word) {
    (void)word;
    if (input_depth == 0) {
        die("Input stack underflow");
    }
    InputStream* is = get_current_stream();
    if (is->fp == NULL) {
        push(-1);       // string input
    }
    else if (is->fp == stdin) {
        push(0);        // stdin input
    }
    else {
        push(fileno(is->fp)); // file input
    }
}

void do_refill(Word* word) {
    (void)word;
    if (refill_buffer()) { // got next line
        push(F_TRUE);
    }
    else {
        push(F_FALSE);      // no more input
    }
}

void do_accept(Word* word) {
    (void)word;
    int max_size = pop();
    char* buffer = mem_ptr(pop());
    if (fgets(buffer, max_size, stdin)) {
        int len = (int)strlen(buffer);
        while (len > 0 &&
                (buffer[len - 1] == '\n' || buffer[len - 1] == '\r')) {
            buffer[len - 1] = '\0'; // remove newline
            len--;
        }
        push(len);
    }
    else {
        push(0); // no input
    }
}

void do_save_input(Word* word) {
    (void)word;
    InputStream* is = get_current_stream();
    InputBuffer* ib = get_current_buffer();

    // push state
    dpush(is->file_offset);
    push(ib->pos);
    push(ib->size);
    push(input_depth);
    push(5);
}

void do_restore_input(Word* word) {
    (void)word;
    int count = pop();
    if (count < 0 || count > stack_depth()) {
        die("Invalid RESTORE-INPUT state");
    }
    if (count != 5) {
        while (count-- > 0) {
            (void)pop();
        }
        push(F_TRUE);
        return;
    }

    int input_p_state = pop();
    int size = pop();
    int pos = pop();
    dint file_offset = dpop();

    if (input_p_state != input_depth || input_depth == 0) {
        push(F_TRUE);
        return;
    }

    InputStream* is = get_current_stream();
    InputBuffer* ib = get_current_buffer();
    if (is->fp != NULL && fileno(is->fp) > 0) { // not for stdin
        if (fseek(is->fp, (long)file_offset, SEEK_SET) != 0 ||
                !refill_buffer()) {
            push(F_TRUE);
            return;
        }
    }

    ib->pos = pos;
    ib->size = size;
    push(F_FALSE);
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

