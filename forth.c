//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "forth.h"
#include "math.h"
#include "system.h"
#include "utils.h"
#include "utlist.h"
#include "utstring.h"
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//-----------------------------------------------------------------------------
// global variables
//-----------------------------------------------------------------------------
VM vm;
#define X(name, ident, flags) \
    int xt##ident;
#include "words.def"
#undef X

//-----------------------------------------------------------------------------
// stacks
//-----------------------------------------------------------------------------
void int_stack_clear(IntStack* stack) {
    stack->size = 0;
}

void int_stack_push(IntStack* stack, int elem) {
    VECTOR_GROW(stack->data, stack->size + 1, stack->capacity, int);
    stack->data[stack->size++] = elem;
}

int int_stack_pop(IntStack* stack) {
    if (stack->size <= 0) {
        die("Stack underflow");
    }
    return stack->data[--stack->size];
}

int int_stack_peek(IntStack* stack, int depth) {
    if (depth < 0 || depth >= stack->size) {
        die("Stack underflow");
    }
    return stack->data[stack->size - depth - 1];
}

void int_stack_dpush(IntStack* stack, dint elem) {
    VECTOR_GROW(stack->data, stack->size + 2, stack->capacity, int);
    stack->data[stack->size++] = (int)UDINT_LOW(elem);
    stack->data[stack->size++] = (int)UDINT_HIGH(elem);
}

dint int_stack_dpop(IntStack* stack) {
    if (stack->size < 2) {
        die("Stack underflow");
    }
    dint high = (dint)stack->data[--stack->size];
    dint low = (dint)stack->data[--stack->size];
    return UDINT_MAKE(high, low);
}

dint int_stack_dpeek(IntStack* stack, int depth) {
    if (depth < 0 || depth >= stack->size / 2) {
        die("Stack underflow");
    }
    dint high = (dint)stack->data[stack->size - (depth * 2) - 1];
    dint low = (dint)stack->data[stack->size - (depth * 2) - 2];
    return UDINT_MAKE(high, low);
}

void int_stack_roll(IntStack* stack, int depth) {
    if (depth < 0 || depth >= stack->size) {
        die("Stack underflow");
    }
    if (depth == 0) {
        ; // ignore
    }
    else {
        int idx = stack->size - 1 - depth;
        int value = stack->data[idx];
        for (int i = idx + 1; i < stack->size; ++i) {
            stack->data[i - 1] = stack->data[i];
        }
        stack->data[stack->size - 1] = value;
    }
}

int int_stack_depth(IntStack* stack) {
    return stack->size;
}

void int_stack_print(IntStack* stack, const char* name) {
    print_fmt("(%s ", name);
    for (int i = 0; i < stack->size; ++i) {
        print_fmt("%d ", stack->data[i]);
    }
    print_fmt(")");
}

void float_stack_clear(FloatStack* stack) {
    stack->size = 0;
}

void float_stack_push(FloatStack* stack, double elem) {
    VECTOR_GROW(stack->data, stack->size + 1, stack->capacity, double);
    stack->data[stack->size++] = elem;
}

double float_stack_pop(FloatStack* stack) {
    if (stack->size <= 0) {
        die("floating point stack underflow");
    }
    return stack->data[--stack->size];
}

double float_stack_peek(FloatStack* stack, int depth) {
    if (depth < 0 || depth >= stack->size) {
        die("floating point stack underflow");
    }
    return stack->data[stack->size - depth - 1];
}

void float_stack_roll(FloatStack* stack, int depth) {
    if (depth < 0 || depth >= stack->size) {
        die("floating point stack underflow");
    }
    if (depth == 0) {
        ; // ignore
    }
    else {
        int idx = stack->size - 1 - depth;
        double value = stack->data[idx];
        for (int i = idx + 1; i < stack->size; ++i) {
            stack->data[i - 1] = stack->data[i];
        }
        stack->data[stack->size - 1] = value;
    }
}

int float_stack_depth(FloatStack* stack) {
    return stack->size;
}

void float_stack_print(FloatStack* stack, const char* name) {
    print_fmt("(%s ", name);
    for (int i = 0; i < stack->size; ++i) {
        print_fmt("%g ", stack->data[i]);
    }
    print_fmt(")");
}

void ptr_stack_clear(PtrStack* stack) {
    stack->size = 0;
}

void ptr_stack_push(PtrStack* stack, void* elem) {
    VECTOR_GROW(stack->data, stack->size + 1, stack->capacity, void*);
    stack->data[stack->size++] = elem;
}

void* ptr_stack_pop(PtrStack* stack) {
    if (stack->size <= 0) {
        die("Stack underflow");
    }
    return stack->data[--stack->size];
}

void* ptr_stack_peek(PtrStack* stack, int depth) {
    if (depth < 0 || depth >= stack->size) {
        die("Stack underflow");
    }
    return stack->data[stack->size - depth - 1];
}

int ptr_stack_depth(PtrStack* stack) {
    return stack->size;
}

void ptr_stack_print(PtrStack* stack, const char* name) {
    print_fmt("(%s ", name);
    for (int i = 0; i < stack->size; ++i) {
        print_fmt("%p ", stack->data[i]);
    }
    print_fmt(")");
}

void control_stack_clear(ControlStack* stack) {
    stack->size = 0;
}

void control_stack_push(ControlStack* stack, ControlStackElem elem) {
    VECTOR_GROW(stack->data, stack->size + 1, stack->capacity, ControlStackElem);
    stack->data[stack->size++] = elem;
}

ControlStackElem control_stack_pop(ControlStack* stack) {
    if (stack->size <= 0) {
        die("Stack underflow");
    }
    return stack->data[--stack->size];
}

ControlStackElem control_stack_peek(ControlStack* stack, int depth) {
    if (depth < 0 || depth >= stack->size) {
        die("Stack underflow");
    }
    return stack->data[stack->size - depth - 1];
}

int control_stack_depth(ControlStack* stack) {
    return stack->size;
}

void interpret_stack_clear(InterpretStack* stack) {
    stack->size = 0;
}

void interpret_stack_push(InterpretStack* stack, InterpretStackElem elem) {
    VECTOR_GROW(stack->data, stack->size + 1, stack->capacity, InterpretStackElem);
    stack->data[stack->size++] = elem;
}

InterpretStackElem interpret_stack_pop(InterpretStack* stack) {
    if (stack->size <= 0) {
        die("Stack underflow");
    }
    return stack->data[--stack->size];
}

InterpretStackElem interpret_stack_peek(InterpretStack* stack, int depth) {
    if (depth < 0 || depth >= stack->size) {
        die("Stack underflow");
    }
    return stack->data[stack->size - depth - 1];
}

int interpret_stack_depth(InterpretStack* stack) {
    return stack->size;
}

void except_stack_clear(ExceptStack* stack) {
    stack->size = 0;
}

void except_stack_push(ExceptStack* stack, ExceptStackElem elem) {
    VECTOR_GROW(stack->data, stack->size + 1, stack->capacity, ExceptStackElem);
    stack->data[stack->size++] = elem;
}

ExceptStackElem except_stack_pop(ExceptStack* stack) {
    if (stack->size <= 0) {
        die("Stack underflow");
    }
    return stack->data[--stack->size];
}

ExceptStackElem except_stack_peek(ExceptStack* stack, int depth) {
    if (depth < 0 || depth >= stack->size) {
        die("Stack underflow");
    }
    return stack->data[stack->size - depth - 1];
}

int except_stack_depth(ExceptStack* stack) {
    return stack->size;
}

//-----------------------------------------------------------------------------
// memory
//-----------------------------------------------------------------------------
void* mem_ptr(int addr) {
    if (addr < 0 || addr >= MEM_SZ) {
        die("Invalid address %d", addr);
    }
    return vm.mem + addr;
}

int mem_addr(const void* p) {
    int addr = (int)((const char*)p - vm.mem);
    if (addr < 0 || addr >= MEM_SZ) {
        die("Invalid address %d", addr);
    }
    return addr;
}

void* alloc_bot(int size, int align) {
    int start = ALIGN(vm.mem_bot, align);
    int end = start + ALIGN(size, align);

    if (size < 0 || end > vm.mem_top) {
        die("Memory overflow");
    }

    vm.mem_bot = end;
    return vm.mem + start;
}

void* alloc_top(int size, int align) {
    int end = vm.mem_top;
    int start = end - ALIGN(size, align);
    if (size < 0 || start < vm.mem_bot) {
        die("Memory overflow");
    }
    vm.mem_top = start;
    return vm.mem + start;
}

int fetch(int addr) {
    int* ptr = (int*)mem_ptr(addr);
    return *ptr;
}

dint dfetch(int addr) {
    dint value;
    memcpy(&value, mem_ptr(addr), sizeof(value));
    return value;
}

void store(int addr, int n) {
    int* ptr = (int*)mem_ptr(addr);
    *ptr = n;
}

void dstore(int addr, dint n) {
    // memcpy because of alignment issues on some platforms
    memcpy(mem_ptr(addr), &n, DCELL_SZ);
}

void plus_store(int addr, int n) {
    int* ptr = (int*)mem_ptr(addr);
    *ptr += n;
}

int c_fetch(int addr) {
    uchar* ptr = (uchar*)mem_ptr(addr);
    return *ptr;
}

void c_store(int addr, int c) {
    uchar* ptr = (uchar*)mem_ptr(addr);
    *ptr = (uchar)c;
}

void fill(int addr, int n, int size) {
    if (size <= 0) {
        return;
    }
    if (addr < 0 || addr + size > MEM_SZ) {
        die("Invalid fill parameters");
    }
    memset(mem_ptr(addr), n, size);
}

void fstore(int addr, double n) {
    // memcpy because of alignment issues on some platforms
    memcpy(mem_ptr(addr), &n, sizeof(double));
}

double ffetch(int addr) {
    // memcpy because of alignment issues on some platforms
    double value;
    memcpy(&value, mem_ptr(addr), sizeof(double));
    return value;
}

void erase(int addr, int size) {
    fill(addr, 0, size);
}

void move(int src, int dst, int size) {
    if (size <= 0) {
        return;
    }
    if (src < 0 || dst < 0 ||
            src + size > MEM_SZ || dst + size > MEM_SZ) {
        die("Invalid move parameters");
    }
    memmove(mem_ptr(dst), mem_ptr(src), size);
}

void comma(int n) {
    int* ptr = (int*)alloc_bot(CELL_SZ, CELL_SZ);
    *ptr = n;
}

void dcomma(dint n) {
    // memcpy because of alignment issues on some platforms
    // align on 4-byte boundary, because this is the dictionary standard cell size
    dstore(mem_addr(alloc_bot(DCELL_SZ, CELL_SZ)), n);
}

void c_comma(int c) {
    uchar* ptr = (uchar*)alloc_bot(CHAR_SZ, CHAR_SZ);
    *ptr = (uchar)c;
}

void f_comma(double n) {
    char* ptr = (char*)alloc_bot(sizeof(double), CELL_SZ);
    memcpy(ptr, &n, sizeof(double));
}

char* str_comma(const char* str, int len) {
    char* alloc_ptr = (char*)alloc_bot(len + 1, CELL_SZ);
    memcpy(alloc_ptr, str, len);
    alloc_ptr[len] = '\0'; // null terminator
    return alloc_ptr;
}

int here(void) {
    return vm.mem_bot;
}

void set_here(int addr) {
    if (addr < 0 || addr > vm.mem_top) {
        die("Invalid address %d", addr);
    }
    vm.mem_bot = addr;
}

void align(void) {
    vm.mem_bot = ALIGN(vm.mem_bot, CELL_SZ);
    if (vm.mem_bot > vm.mem_top) {
        die("Memory overflow");
    }
}

void falign(void) {
    vm.mem_bot = ALIGN(vm.mem_bot, FCELL_SZ);
    if (vm.mem_bot > vm.mem_top) {
        die("Memory overflow");
    }
}

void allot(int size) {
    int mem_bot = vm.mem_bot + size;
    if (mem_bot < 0 || mem_bot > vm.mem_top) {
        die("Memory overflow");
    }
    vm.mem_bot = mem_bot;
}

int unused(void) {
    return vm.mem_top - vm.mem_bot;
}

//-----------------------------------------------------------------------------
// dictionary
//-----------------------------------------------------------------------------
Word* add_word(const char* name, int len, int flags, CODE code) {
    char* alloc_name = str_comma(name, len);
    Word* word = (Word*)alloc_bot(sizeof(Word), DCELL_SZ);

    word->name = alloc_name;
    word->immediate = (flags & F_IMMEDIATE) != 0;
    word->hidden = (flags & F_HIDDEN) != 0;
    word->smudge = false;
    word->assignable = false;

    word->code = code;
    word->param = here();   // point at start of parameter field

    // link the new word into the dictionary list
    DL_PREPEND(vm.words, word);
    return word;
}

Word* find_word(const char* name, int len) {
    if (len <= 0) {
        return NULL;
    }

    Word* word;
    DL_FOREACH(vm.words, word) {
        if (!word->smudge &&
                !word->hidden &&
                (int)strlen(word->name) == len &&
                case_compare_n(name, word->name, len) == 0) {
            return word;
        }
    }

    return NULL;
}

Word* parse_create(int flags, CODE code) {
    int len;
    const char* name = parse_word(BL, &len);
    if (len <= 0) {
        die("Missing word name");
    }
    return add_word(name, len, flags, code);
}

Word* latest(void) {
    return vm.words; // return the most recently added word
}

int word_xt(Word* word) {
    if (word == NULL) {
        die("Invalid word address");
    }
    return mem_addr(word);
}

//-----------------------------------------------------------------------------
// WORD buffer
//-----------------------------------------------------------------------------

static char* copy_transient_string(const char* str,
                                   int prefix_len, int len, int suffix_len
                                  ) {
    int total_len = prefix_len + len + suffix_len;
    if (prefix_len < 0 || len < 0 || suffix_len < 0 || total_len > WORDBUF_SZ) {
        die("Invalid string length: %d", total_len);
    }
    if (vm.user->wordbuf_pos + total_len > WORDBUF_SZ) {
        vm.user->wordbuf_pos = 0;   // overwrite from start of buffer
    }

    char* buffer = vm.user->wordbuf + vm.user->wordbuf_pos;
    vm.user->wordbuf_pos += total_len;
    memset(buffer, 0, prefix_len);
    memcpy(buffer + prefix_len, str, len);
    memset(buffer + prefix_len + len, 0, suffix_len);
    return buffer;
}

// returns pointer to zero-terminated string in wordbuf
char* add_stringz(const char* str, int len) {
    char* ptr = copy_transient_string(str, 0, len, 1);
    ptr[len] = '\0'; // null terminator
    return ptr;
}

// returns pointer to counted string in wordbuf
char* add_counted_str(const char* word, int len) {
    if (len < 0 || len > 255) {
        die("Invalid word length: %d", len);
    }
    char* ptr = copy_transient_string(word, 1, len, 0);
    ptr[0] = (char)len; // store length in first byte
    return ptr;
}

// return pointer to new string transient area
char* add_transient_string(const char* str, int len) {
    return copy_transient_string(str, 0, len, 0);
}

//-----------------------------------------------------------------------------
// Number buffer
//-----------------------------------------------------------------------------
void numout_start(void) {
    vm.user->number_buffer_pos = NUMBER_SZ;
    vm.user->number_buffer[--vm.user->number_buffer_pos] = '\0';  // null terminator
}

void numout_add_char(int c) {
    if (vm.user->number_buffer_pos == 0) {
        die("Number buffer overflow");
    }
    vm.user->number_buffer[--vm.user->number_buffer_pos] = (char)c;
}

void numout_add_digit(int digit) {
    char c = (digit < 10) ? (char)('0' + digit) : (char)('A' + digit - 10);
    numout_add_char(c);
}

void numout_add_sign(int sign) {
    if (sign < 0) {
        numout_add_char('-');
    }
}

void numout_add_string(const char* str, int len) {
    // add in reverse order because the number buffer is built backwards
    for (int i = len - 1; i >= 0; i--) {
        numout_add_char(str[i]);
    }
}

void numout_convert_digit(udint* n, int base) {
    int digit = (int)(*n % base);
    numout_add_digit(digit);
    *n /= (unsigned int)base;
}

void numout_convert_all_digits(udint* n, int base) {
    do {
        numout_convert_digit(n, base);
    }
    while (*n != 0);
}

const char* numout_finish(int* len) {
    *len = NUMBER_SZ - vm.user->number_buffer_pos - 1; // exclude null terminator
    return vm.user->number_buffer + vm.user->number_buffer_pos;
}

void print_number_space(dint n) {
    int sign = (n < 0) ? -1 : 1;
    udint abs_n = (udint)(n * sign);
    numout_start();
    numout_convert_all_digits(&abs_n, vm.user->base);
    numout_add_sign(sign);
    int len;
    const char* str = numout_finish(&len);
    print_string(str, len);
    print_char(BL);
}

void print_unsigned_number_space(udint n) {
    numout_start();
    numout_convert_all_digits(&n, vm.user->base);
    int len;
    const char* str = numout_finish(&len);
    print_string(str, len);
    print_char(BL);
}

void print_number_width(dint n, int width) {
    int sign = (n < 0) ? -1 : 1;
    udint abs_n = (udint)(n * sign);
    numout_start();
    numout_convert_all_digits(&abs_n, vm.user->base);
    numout_add_sign(sign);
    int len;
    const char* str = numout_finish(&len);
    for (int i = 0; i < width - len; i++) {
        print_char(BL);
    }
    print_string(str, len);
}

void print_unsigned_number_width(udint n, int width) {
    numout_start();
    numout_convert_all_digits(&n, vm.user->base);
    int len;
    const char* str = numout_finish(&len);
    for (int i = 0; i < width - len; i++) {
        print_char(BL);
    }
    print_string(str, len);
}

static void number_to_fixed(UT_string* digits, double n, int precision,
                            bool remove_period) {
    utstring_clear(digits);
    utstring_printf(digits, "%.*f", precision - 1, n);

    // Trim trailing zeros and decimal point
    while (utstring_len(digits) > 0 &&
            utstring_body(digits)[utstring_len(digits) - 1] == '0') {
        utstring_body(digits)[utstring_len(digits) - 1] = '\0';
        utstring_len(digits)--;
    }
    if (remove_period &&
            utstring_len(digits) > 0 &&
            utstring_body(digits)[utstring_len(digits) - 1] == '.') {
        utstring_body(digits)[utstring_len(digits) - 1] = '\0';
        utstring_len(digits)--;
    }
}

void print_number_fixed(double n) {
    if (fabs(n) < DBL_EPSILON) {
        printf("0. ");
    }
    else {
        UT_string* digits;
        utstring_new(digits);
        number_to_fixed(digits, n, vm.precision, false);
        printf("%s ", utstring_body(digits));
        utstring_free(digits);
    }
}

void print_number_engineering(double n) {
    if (n == 0.0) {
        printf("0. ");
    }
    else if (!isfinite(n)) {
        printf("%g ", n);
    }
    else {
        char scientific[64];
        snprintf(scientific, sizeof(scientific), "%.16e", n);
        char* exponent_pos = strchr(scientific, 'e');
        xassert(exponent_pos != NULL);
        int exponent = atoi(exponent_pos + 1);
        *exponent_pos = '\0';
        int eng_exponent = exponent >= 0
                           ? exponent - (exponent % 3)
                           : exponent - ((exponent % 3 + 3) % 3);
        double significand = strtod(scientific, NULL) * pow(10.0,
                             exponent - eng_exponent);

        UT_string* digits;
        utstring_new(digits);
        number_to_fixed(digits, significand, vm.precision, true);
        if (strcmp(utstring_body(digits), "1000") == 0 ||
                strcmp(utstring_body(digits), "-1000") == 0) {
            eng_exponent += 3;
            number_to_fixed(digits, significand / 1000.0, vm.precision, true);
        }

        utstring_printf(digits, "E%d ", eng_exponent);
        printf("%s", utstring_body(digits));
        utstring_free(digits);
    }
}

void print_number_scientific(double n) {
    char digits[64];
    snprintf(digits, sizeof(digits), "%.*E", vm.precision - 1, n);
    char* exponent_pos = strchr(digits, 'E');
    if (exponent_pos == NULL) {
        printf("%s ", digits);
        return;
    }

    int exponent = atoi(exponent_pos + 1);
    *exponent_pos = '\0';
    char* end = exponent_pos;
    if (strchr(digits, '.') != NULL) {
        while (end > digits && end[-1] == '0') {
            *--end = '\0';
        }
        if (end > digits && end[-1] == '.') {
            *--end = '\0';
        }
    }
    printf("%sE%+d ", digits, exponent);
}

//-----------------------------------------------------------------------------
// Input buffers
//-----------------------------------------------------------------------------

static bool only_blanks(const char* str, int len) {
    for (int i = 0; i < len; ++i) {
        if (!is_space(str[i])) {
            return false;
        }
    }
    return true;
}

static char to_upper(char c) {
    if (c >= 'a' && c <= 'z') {
        return (char)(c - ('a' - 'A'));
    }
    return c;
}

static void alloc_buffer(void) {
    if (vm.user->input_depth >= INPUT_STACK) {
        die("Input stack overflow");
    }
    InputBuffer* ib = &vm.user->input_buffer[vm.user->input_depth];
    vm.user->input_depth++;

    ib->fp = NULL;
    ib->needs_close = false;
    ib->file_offset = 0;
    ib->source = ib->buffer;
    memset(ib->buffer, 0, BUFFER_SZ);
    ib->size = 0;
    ib->pos = 0;
    ib->blk = 0;
    ib->file_id = 0;
}

static InputBuffer* get_current_buffer(void) {
    if (vm.user->input_depth <= 0) {
        die("Input stack underflow");
    }
    return &vm.user->input_buffer[vm.user->input_depth - 1];
}

void clear_input(void) {
    while (vm.user->input_depth > 0) {
        input_pop();
    }
}

void input_push_fh(FILE* fp) {
    if (vm.user->input_depth >= INPUT_STACK) {
        die("Input stack overflow");
    }

    alloc_buffer();
    InputBuffer* ib = get_current_buffer();
    ib->fp = fp;
    ib->needs_close = false;
}

void input_push_file(const char* filename) {
    if (vm.user->input_depth >= INPUT_STACK) {
        die("Input stack overflow");
    }

    // open in binary mode so that fseek and ftell work correctly on Windows
    FILE* fp = fopen(filename, "rb");
    if (fp == NULL) {
        die("Open file %s failed", filename);
    }

    alloc_buffer();
    InputBuffer* ib = get_current_buffer();
    ib->fp = fp;
    ib->needs_close = true;
}

void input_push_str(const char* str, int len) {
    if (vm.user->input_depth >= INPUT_STACK) {
        die("Input stack overflow");
    }

    if (len > BUFFER_SZ) {
        die("Input buffer overflow");
    }

    alloc_buffer();
    InputBuffer* ib = get_current_buffer();
    ib->source = str;
    memcpy(ib->buffer, str, len);
    ib->pos = 0;
    ib->size = len;
}

void input_push_blk(int blk) {
    if (vm.user->input_depth >= INPUT_STACK) {
        die("Input stack overflow");
    }
    Block* block = blocks_get(&vm.user->blocks, blk, true);

    alloc_buffer();
    InputBuffer* ib = get_current_buffer();
    ib->source = block->data;
    memcpy(ib->buffer, block->data, BLOCK_SZ);
    ib->pos = 0;
    ib->size = BLOCK_SZ;
    ib->blk = blk;
}

void input_push_file_id(int file_id) {
    if (file_id <= 0) {
        die("Invalid file ID %d", file_id);
    }

    if (vm.user->input_depth >= INPUT_STACK) {
        die("Input stack overflow");
    }

    alloc_buffer();
    InputBuffer* ib = get_current_buffer();
    ib->file_id = file_id;
}

void input_pop(void) {
    if (vm.user->input_depth <= 0) {
        die("Input stack underflow");
    }

    InputBuffer* ib = &vm.user->input_buffer[vm.user->input_depth - 1];
    if (ib->needs_close && ib->fp != NULL) {
        fclose(ib->fp);
    }
    vm.user->input_depth--;
}

// read the next line from the current input stream into the current input buffer
bool refill_buffer(void) {
    InputBuffer* ib = get_current_buffer();

    // check if reading from a block
    if (ib->blk > 0) {
        if (ib->blk + 1 >= blocks_num_blocks(&vm.user->blocks)) {
            return false;   // next block does not exist
        }

        ++ib->blk;
        Block* block = blocks_get(&vm.user->blocks, ib->blk, true);
        ib->source = block->data;
        memcpy(ib->buffer, block->data, BLOCK_SZ);
        ib->pos = 0;
        ib->size = BLOCK_SZ;
        return true;
    }

    // check if reading from file ID
    if (ib->file_id > 0) {
        int ec;
        int ok;
        int num_read = files_read_line(&vm.files, ib->file_id, ib->buffer, BUFFER_SZ,
                                       &ok, &ec);
        if (num_read < 0) {
            die("Failed to read input file: %d", ec);
        }
        if (!ok) {
            return false; // no more input
        }
        ib->pos = 0;
        ib->size = num_read;
        ib->source = ib->buffer;
        return true;
    }

    // check if reading from a string
    if (ib->fp == NULL) {
        return false; // no more input or reading string
    }

    // collect file offset before reading the next line
    if (ib->fp != NULL && fileno(ib->fp) > 0) { // not for stdin
        ib->file_offset = ftell(ib->fp);
    }

    if (fgets(ib->buffer, BUFFER_SZ, ib->fp) == NULL) {
        ib->pos = 0;
        ib->size = 0;
        return false; // no more input
    }
    int len = (int)strlen(ib->buffer);
    if (len == BUFFER_SZ - 1) {
        die("Input line too long");
    }

    ib->pos = 0;
    ib->size = len;
    ib->source = ib->buffer;
    return true;
}

void f_evaluate(const char* str, int len) {
    // PUSH an interpreter frame
    InterpretStackElem elem = { 0 };
    elem.ip = vm.ip;
    elem.input_depth = vm.user->input_depth + 1;
    IS_PUSH(elem);
    input_push_str(str, len);

    vm.pending_xt = xtQUIT_NEXT;
}

void f_load(int blk) {
    // PUSH an interpreter frame
    InterpretStackElem elem = { 0 };
    elem.ip = vm.ip;
    elem.input_depth = vm.user->input_depth + 1;
    elem.next_blk = blk + 1;
    elem.last_blk = blk;
    IS_PUSH(elem);
    input_push_blk(blk);

    vm.pending_xt = xtQUIT_NEXT;
}

void f_thru(int blk1, int blk2) {
    // PUSH an interpreter frame
    InterpretStackElem elem = { 0 };
    elem.ip = vm.ip;
    elem.input_depth = vm.user->input_depth + 1;
    elem.next_blk = blk1 + 1;
    elem.last_blk = blk2;
    IS_PUSH(elem);
    input_push_blk(blk1);

    vm.pending_xt = xtQUIT_NEXT;
}

static bool skip_leading_spaces(InputBuffer* ib, char delimiter) {
    bool skipped = false;
    while (delimiter == BL &&
            ib->pos < ib->size &&
            is_space(ib->buffer[ib->pos])
          ) {
        ib->pos++;
        skipped = true;
    }
    return skipped;
}

static const char* collect_word(InputBuffer* ib, char delimiter, int* len) {
    *len = 0;

    // check for end of buffer
    if (ib->pos >= ib->size) {
        return &ib->buffer[ib->pos];    // *len = 0, return pointer to end of buffer
    }

    // find word
    const char* ret = ib->buffer + ib->pos;
    const char* end = ib->buffer + ib->size;
    const char* q = ret;
    if (delimiter == BL) {
        while (q < end && !is_space(*q)) {
            q++;
        }
    }
    else {
        while (q < end && *q != delimiter) {
            q++;
        }
    }

    *len = (int)(q - ret);
    ib->pos += *len;
    if (ib->pos < ib->size) {
        ib->pos++;
    }

    return ret;
}

const char* parse_word(char delimiter, int* len) {
    *len = 0;
    InputBuffer* ib = get_current_buffer();
    skip_leading_spaces(ib, delimiter);
    return collect_word(ib, delimiter, len);
}

const char* parse_word_to_depth(char delimiter, int min_depth, int* len) {
    *len = 0;

    while (vm.user->input_depth > 0) {
        InputBuffer* ib = get_current_buffer();

        // skip spaces
        if (skip_leading_spaces(ib, delimiter)) {
            continue;
        }

        // check for end of buffer
        if (ib->pos >= ib->size) {
            if (ib->blk == 0 && refill_buffer()) { // got next line
                continue;
            }

            // do not go below min_depth, return NULL to indicate no more input
            if (vm.user->input_depth <= min_depth) {
                return NULL;
            }

            // no more input in current stream, pop it
            input_pop();
            continue;
        }

        // find word
        return collect_word(ib, delimiter, len);
    }

    return NULL; // no more input
}

const char* parse_backslash_escaped_string(int* len) {
    *len = 0;
    UT_string* str;
    utstring_new(str);

    InputBuffer* ib = get_current_buffer();
    while (ib->pos < ib->size) {
        char c = ib->buffer[ib->pos++];
        if (c == '\0') {
            break; // end of buffer
        }
        else if (c == '"') {
            ib->pos++; // skip the closing quote
            break; // end of string
        }
        else if (c == '\\') {
            if (ib->pos >= ib->size) {
                break; // end of buffer
            }
            c = ib->buffer[ib->pos++];
            switch (c) {
            case 'a':
                utstring_printf(str, "%c", '\a');
                break;
            case 'b':
                utstring_printf(str, "%c", '\b');
                break;
            case 'e':
                utstring_printf(str, "%c", 0x1b);
                break;
            case 'f':
                utstring_printf(str, "%c", '\f');
                break;
            case 'l':
                utstring_printf(str, "%c", '\n');
                break;
            case 'm':
                utstring_printf(str, "%c%c", '\r', '\n');
                break;
            case 'n':
                utstring_printf(str, "%c", '\n');
                break;
            case 'q':
                utstring_printf(str, "%c", '"');
                break;
            case 'r':
                utstring_printf(str, "%c", '\r');
                break;
            case 't':
                utstring_printf(str, "%c", '\t');
                break;
            case 'v':
                utstring_printf(str, "%c", '\v');
                break;
            case 'z':
                utstring_printf(str, "%c", 0);
                break;
            case '"':
                utstring_printf(str, "%c", '"');
                break;
            case '\\':
                utstring_printf(str, "%c", '\\');
                break;
            case 'x':
                if (ib->pos + 1 < ib->size &&
                        is_xdigit(ib->buffer[ib->pos]) &&
                        is_xdigit(ib->buffer[ib->pos + 1])
                   ) {
                    char hex[3] = { ib->buffer[ib->pos], ib->buffer[ib->pos + 1], '\0' };
                    int hex_value = (int)strtol(hex, NULL, 16);
                    utstring_printf(str, "%c", (char)hex_value);
                    ib->pos += 2;
                }
                break;
            default:
                break; // ignore all other characters after backslash
            }
        }
        else {
            utstring_printf(str, "%c", c);
        }
    }

    // return copy of string in word buffer
    *len = (int)utstring_len(str);
    const char* ret = add_stringz(utstring_body(str), *len);
    utstring_free(str);
    return ret;
}

//-----------------------------------------------------------------------------
// Number parsing
//-----------------------------------------------------------------------------
static int char_to_digit(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    else if (c >= 'A' && c <= 'Z') {
        return c - 'A' + 10;
    }
    else if (c >= 'a' && c <= 'z') {
        return c - 'a' + 10;
    }
    else {
        return -1;    // not a digit
    }
}

static bool parse_sign(const char** str, const char* end, int* sign) {
    bool has_sign = false;
    while (*str < end && (**str == '+' ||** str == '-')) {
        if (**str == '-') {
            *sign *= -1;
        }
        (*str)++;
        has_sign = true;
    }
    return has_sign;
}

static int parse_digits(const char** str, const char* end, int base,
                        dint* value) {
    int digit_count = 0;
    while (*str < end) {
        int digit = char_to_digit(**str);
        if (digit < 0 || digit >= base) {
            break; // not a valid digit for the given base
        }
        *value = (*value * base) + (dint)digit;
        (*str)++;
        digit_count++;
    }
    return digit_count;
}

// parse number with optional sign (+-)
// accept $ as hex prefix, # as decimal prefix, % as binary prefix, 'a' as quoted character
// skip punctuation ( , . + - / : )
// if punctuation found, set DPL to number of digits after last punctuation, return double cell
// return true if ok, false if error
bool parse_number(const char* str, int len, bool* is_double, dint* value) {
    static const char* punctuation = ",.+-/:";

    // init output vars
    int sign = 1;
    int base = vm.user->base;
    vm.user->dpl = -1;
    const char* p = str;
    const char* end = str + len;
    *is_double = false;
    *value = 0;

    // check sign before number prefix
    parse_sign(&p, end, &sign);
    if (p >= end) {
        return false;    // no number
    }

    // check base prefix and quoted character
    switch (*p) {
    case '#':
        base = 10;
        p++;
        break;
    case '$':
        base = 16;
        p++;
        break;
    case '%':
        base = 2;
        p++;
        break;
    case '\'':
        if (end - p == 3 && p[2] == '\'') {
            *value = sign * (dint)(unsigned char)(p[1]);
            *is_double = false;
            return true;
        }
        break;
    }

    // check sign after number prefix
    parse_sign(&p, end, &sign);
    if (p >= end) {
        return false;    // no number
    }

    // collect digits
    bool found_digits = false;
    while (p < end) {
        int num_digits = parse_digits(&p, end, base, value);
        if (num_digits > 0) {
            found_digits = true;
            if (*is_double) {
                vm.user->dpl += num_digits;
            }
        }
        else if (strchr(punctuation, *p) != NULL) {
            ++p;
            vm.user->dpl = 0;
            *is_double = true;
        }
        else {
            return false;    // digit not in BASE
        }
    }
    if (!found_digits) {
        return false;    // no digits found
    }

    *value *= sign;
    return true;
}

bool parse_float(const char* str, int len, bool needs_exp, double* value) {
    *value = 0.0;
    if (vm.user->base != 10) {
        return false;   // needs base 10 for floating point
    }

    const char* p = str;
    const char* end = str + len;
    int sign = 1;
    int exp_sign = 1;
    dint dummy = 0;

    // start with a sign, digits*, '.'?, digits*
    parse_sign(&p, end, &sign);

    const char* start_mantissa = p;
    int num_digits = parse_digits(&p, end, 10, &dummy);
    if (p < end && *p == '.') {
        ++p;
        num_digits += parse_digits(&p, end, 10, &dummy);
    }
    const char* end_mantissa = p;
    if (num_digits == 0) {
        return false;
    }

    // check for mandatory exponent
    if (needs_exp && p >= end) {
        return false;
    }

    // end of string, no exponent, just convert mantissa to double
    if (p >= end) {
        sprintf(vm.user->number_buffer,
                "%s%.*s",
                sign < 0 ? "-" : "",
                (int)(end_mantissa - start_mantissa), start_mantissa);
        char* endptr;
        *value = strtod(vm.user->number_buffer, &endptr);
        return *endptr == '\0'; // check if conversion was successful
    }

    // optional exponent 'e' 'd' or sign, digits+
    if (to_upper(*p) != 'D' && to_upper(*p) != 'E' &&
            *p != '+' && *p != '-') {
        return false;
    }
    if (to_upper(*p) == 'D' || to_upper(*p) == 'E') {
        p++;
    }
    parse_sign(&p, end, &exp_sign);

    const char* start_exponent = p;
    int num_digits_exp = parse_digits(&p, end, 10, &dummy);
    const char* end_exponent = p;
    if (p < end) {
        return false;    // extra characters after number
    }

    sprintf(vm.user->number_buffer,
            "%s%.*s",
            sign < 0 ? "-" : "",
            (int)(end_mantissa - start_mantissa), start_mantissa);
    if (num_digits_exp > 0) {
        sprintf(vm.user->number_buffer + strlen(vm.user->number_buffer),
                "E%s%.*s",
                exp_sign < 0 ? "-" : "",
                (int)(end_exponent - start_exponent), start_exponent);
    }
    char* endptr;
    *value = strtod(vm.user->number_buffer, &endptr);
    return *endptr == '\0'; // check if conversion was successful
}

static int _number(bool do_error) {
    int len = POP();
    int addr = POP();
    char* str = mem_ptr(addr);
    dint value;
    bool is_double;
    if (parse_number(str, len, &is_double, &value)) {
        if (is_double) {
            DPUSH(value);
            return 2;
        }
        else {
            PUSH((int)value);
            return 1;
        }
    }
    else {
        if (do_error) {
            die("Invalid number: %.*s", len, str);
        }
        return 0;
    }
}

void f_number_q(void) {
    int num_cells = _number(false);
    PUSH(num_cells);
}

void f_number(void) {
    _number(true);  // DPL=-1 for single cell, DPL>=0 for double cell
}

void f_to_number(void) {
    uint len = POP();
    uint addr = POP();
    udint n = (udint)DPOP();
    const char* str = mem_ptr(addr);
    int digit;
    while (len > 0 && (digit = char_to_digit(*str)) >= 0
            && digit < vm.user->base) {
        n = n * vm.user->base + digit;
        str++;
        len--;
    }
    DPUSH(n);
    PUSH(mem_addr(str));
    PUSH(len);
}

void f_convert(void) {
    int addr = POP();
    udint n = (udint)DPOP();
    const char* cstr = mem_ptr(addr);
    int len = (uchar) * cstr;
    const char* str = cstr + 1;
    int digit;
    while (len > 0 && (digit = char_to_digit(*str)) >= 0
            && digit < vm.user->base) {
        n = n * vm.user->base + digit;
        str++;
        len--;
    }
    DPUSH(n);
    PUSH(mem_addr(str));
}

void f_to_float(void) {
    int len = POP();
    int addr = POP();
    const char* str = mem_ptr(addr);
    if (only_blanks(str, len)) {
        F_PUSH(0.0);
        PUSH(F_TRUE);
    }
    else {
        double value = 0.0;
        if (parse_float(str, len, false, &value)) {
            F_PUSH(value);
            PUSH(F_TRUE);
        }
        else {
            PUSH(F_FALSE);
        }
    }
}

//-----------------------------------------------------------------------------
// define primitives
//-----------------------------------------------------------------------------
void fBL(Word* word) {
    (void)word;
    PUSH(BL);
}

void fPAD(Word* word) {
    (void)word;
    PUSH(mem_addr(vm.user->pad));
}

void fFALSE(Word* word) {
    (void)word;
    PUSH(F_FALSE);
}

void fTRUE(Word* word) {
    (void)word;
    PUSH(F_TRUE);
}

void fBASE(Word* word) {
    (void)word;
    PUSH(mem_addr(&vm.user->base));
}

void fDECIMAL(Word* word) {
    (void)word;
    vm.user->base = 10;
}

void fHEX(Word* word) {
    (void)word;
    vm.user->base = 16;
}

void fPLUS(Word* word) {
    (void)word;
    PUSH(POP() + POP());
}

void fSTAR(Word* word) {
    (void)word;
    PUSH(POP() * POP());
}

void fMINUS(Word* word) {
    (void)word;
    int b = POP();
    PUSH(POP() - b);
}

void fSLASH(Word* word) {
    (void)word;
    int b = POP();
    PUSH(f_div(POP(), b));
}

void fMOD(Word* word) {
    (void)word;
    int b = POP();
    PUSH(f_mod(POP(), b));
}

void fSLASH_MOD(Word* word) {
    (void)word;
    int b = POP();
    int a = POP();
    int q = f_div(a, b);
    int r = f_mod(a, b);
    PUSH(r);
    PUSH(q);
}

void fSTAR_SLASH(Word* word) {
    (void)word;
    int c = POP();
    int b = POP();
    int a = POP();
    int quot, rem;
    f_mul_div_mod(a, b, c, &quot, &rem);
    PUSH(quot);
}

void fSTAR_SLASH_MOD(Word* word) {
    (void)word;
    int c = POP();
    int b = POP();
    int a = POP();
    int quot, rem;
    f_mul_div_mod(a, b, c, &quot, &rem);
    PUSH(rem);
    PUSH(quot);
}

void fFM_SLASH_MOD(Word* word) {
    (void)word;
    dint n = (dint)POP();
    dint d = DPOP();

    dint rem = f_dmod(d, n);
    dint quot = f_ddiv(d, n);

    if (quot < INT_MIN || quot > INT_MAX) {
        die("Division overflow");
    }

    PUSH((int)rem);
    PUSH((int)quot);
}

void fUM_SLASH_MOD(Word* word) {
    (void)word;
    udint n = (uint)POP();
    udint d = DPOP();

    if (n == 0) {
        die("Division by zero");
    }

    udint rem = d % n;
    udint quot = d / n;

    if (quot > UINT_MAX) {
        die("Division overflow");
    }

    PUSH((int)(uint)rem);
    PUSH((int)(uint)quot);
}

void fSM_SLASH_REM(Word* word) {
    (void)word;
    dint n = (dint)POP();
    dint d = DPOP();

    if (n == 0) {
        die("Division by zero");
    }
    if (d == INT64_MIN && n == -1) {
        die("Division overflow");
    }

    dint rem = d % n;
    dint quot = d / n;

    if (quot < INT_MIN || quot > INT_MAX) {
        die("Division overflow");
    }

    PUSH((int)rem);
    PUSH((int)quot);
}

void fM_STAR(Word* word) {
    (void)word;
    dint b = (dint)POP();
    dint a = (dint)POP();

    DPUSH(a * b);
}

void fM_STAR_SLASH(Word* word) {
    (void)word;
    int n2 = POP();
    int n1 = POP();
    dint d = DPOP();
    dint result = f_m_star_div(d, n1, n2);
    DPUSH(result);
}

void fM_PLUS(Word* word) {
    (void)word;
    int n = POP();
    dint d = DPOP();
    DPUSH(d + n);
}

void fONE_PLUS(Word* word) {
    (void)word;
    PUSH(POP() + 1);
}

void fONE_MINUS(Word* word) {
    (void)word;
    PUSH(POP() - 1);
}

void f2STAR(Word* word) {
    (void)word;
    PUSH(POP() * 2);
}

void f2SLASH(Word* word) {
    (void)word;
    PUSH(f_div(POP(), 2));
}

void fNEGATE(Word* word) {
    (void)word;
    PUSH(-POP());
}

void fS_TO_D(Word* word) {
    (void)word;
    dint value = (dint)(int)POP();
    DPUSH(value);
}

void fUM_STAR(Word* word) {
    (void)word;
    udint b = (uint)POP();
    udint a = (uint)POP();
    udint result = a * b;
    DPUSH(result);
}

void fABS(Word* word) {
    (void)word;
    int value = POP();
    PUSH(value < 0 ? -value : value);
}

void fMAX(Word* word) {
    (void)word;
    int b = POP();
    int a = POP();
    PUSH(a > b ? a : b);
}

void fMIN(Word* word) {
    (void)word;
    int b = POP();
    int a = POP();
    PUSH(a < b ? a : b);
}

void fCHAR_PLUS(Word* word) {
    (void)word;
    PUSH(POP() + 1);
}

void fCHARS(Word* word) {
    (void)word;
    PUSH(POP() * 1);
}

void fCELL_PLUS(Word* word) {
    (void)word;
    PUSH(POP() + CELL_SZ);
}

void fCELLS(Word* word) {
    (void)word;
    PUSH(POP() * CELL_SZ);
}

void fWITHIN(Word* word) {
    (void)word;
    uint hi = POP();
    uint lo = POP();
    uint x = POP();
    PUSH(F_BOOL(f_within(x, lo, hi)));
}

void fAND(Word* word) {
    (void)word;
    PUSH(POP() & POP());
}

void fOR(Word* word) {
    (void)word;
    PUSH(POP() | POP());
}

void fXOR(Word* word) {
    (void)word;
    PUSH(POP() ^ POP());
}

void fINVERT(Word* word) {
    (void)word;
    PUSH(~POP());
}

void fLSHIFT(Word* word) {
    (void)word;
    uint count = POP();
    uint n = POP();
    PUSH(n << count);
}

void fRSHIFT(Word* word) {
    (void)word;
    uint count = POP();
    uint n = POP();
    PUSH(n >> count);
}

void fEQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(POP() == POP()));
}

void fDIFFERENT(Word* word) {
    (void)word;
    PUSH(F_BOOL(POP() != POP()));
}

void fLESS(Word* word) {
    (void)word;
    int b = POP();
    PUSH(F_BOOL(POP() < b));
}

void fGREATER(Word* word) {
    (void)word;
    int b = POP();
    PUSH(F_BOOL(POP() > b));
}

void fLESS_EQUAL(Word* word) {
    (void)word;
    int b = POP();
    PUSH(F_BOOL(POP() <= b));
}

void fGREATER_EQUAL(Word* word) {
    (void)word;
    int b = POP();
    PUSH(F_BOOL(POP() >= b));
}

void fU_LESS(Word* word) {
    (void)word;
    unsigned int b = POP();
    PUSH(F_BOOL((unsigned)POP() < b));
}

void fU_GREATER(Word* word) {
    (void)word;
    unsigned int b = POP();
    PUSH(F_BOOL((unsigned)POP() > b));
}

void fU_LESS_EQUAL(Word* word) {
    (void)word;
    unsigned int b = POP();
    PUSH(F_BOOL((unsigned)POP() <= b));
}

void fU_GREATER_EQUAL(Word* word) {
    (void)word;
    unsigned int b = POP();
    PUSH(F_BOOL((unsigned)POP() >= b));
}

void fZERO_EQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(POP() == 0));
}

void fZERO_DIFFERENT(Word* word) {
    (void)word;
    PUSH(F_BOOL(POP() != 0));
}

void fZERO_LESS(Word* word) {
    (void)word;
    PUSH(F_BOOL(POP() < 0));
}

void fZERO_GREATER(Word* word) {
    (void)word;
    PUSH(F_BOOL(POP() > 0));
}

void fZERO_LESS_EQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(POP() <= 0));
}

void fZERO_GREATER_EQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(POP() >= 0));
}

void fSTORE(Word* word) {
    (void)word;
    int addr = POP();
    int value = POP();
    store(addr, value);
}

void fFETCH(Word* word) {
    (void)word;
    int addr = POP();
    PUSH(fetch(addr));
}

void fFSTORE(Word* word) {
    (void)word;
    int addr = POP();
    double value = F_POP();
    fstore(addr, value);
}

void fFFETCH(Word* word) {
    (void)word;
    int addr = POP();
    F_PUSH(ffetch(addr));
}

void fPLUS_STORE(Word* word) {
    (void)word;
    int addr = POP();
    int value = POP();
    plus_store(addr, value);
}

void fCSTORE(Word* word) {
    (void)word;
    int addr = POP();
    char value = (char)POP();
    c_store(addr, value);
}

void fCFETCH(Word* word) {
    (void)word;
    int addr = POP();
    PUSH((int)c_fetch(addr));
}

void f2STORE(Word* word) {
    (void)word;
    int addr = POP();
    dint value = DPOP();
    dstore(addr, value);
}

void f2FETCH(Word* word) {
    (void)word;
    int addr = POP();
    DPUSH(dfetch(addr));
}

void fFILL(Word* word) {
    (void)word;
    char value = (char)POP();
    int len = POP();
    int addr = POP();
    fill(addr, value, len);
}

void fERASE(Word* word) {
    (void)word;
    int len = POP();
    int addr = POP();
    erase(addr, len);
}

void fMOVE(Word* word) {
    (void)word;
    int len = POP();
    int dest = POP();
    int src = POP();
    move(src, dest, len);
}

void fDROP(Word* word) {
    (void)word;
    POP();
}

void fSWAP(Word* word) {
    (void)word;
    int a = POP();
    int b = POP();
    PUSH(a);
    PUSH(b);
}

void fDUP(Word* word) {
    (void)word;
    PUSH(PEEK(0));
}

void fQUERY_DUP(Word* word) {
    (void)word;
    int a = PEEK(0);
    if (a) {
        PUSH(a);
    }
}

void fOVER(Word* word) {
    (void)word;
    int a = POP();
    int b = POP();
    PUSH(b);
    PUSH(a);
    PUSH(b);
}

void fROT(Word* word) {
    (void)word;
    int c = POP();
    int b = POP();
    int a = POP();
    PUSH(b);
    PUSH(c);
    PUSH(a);
}

void fMINUS_ROT(Word* word) {
    (void)word;
    int c = POP();
    int b = POP();
    int a = POP();
    PUSH(c);
    PUSH(a);
    PUSH(b);
}

void fDEPTH(Word* word) {
    (void)word;
    PUSH(DEPTH());
}

void fNIP(Word* word) {
    (void)word;
    int a = POP();
    POP();
    PUSH(a);
}

void fPICK(Word* word) {
    (void)word;
    PUSH(PEEK(POP()));
}

void fROLL(Word* word) {
    (void)word;
    ROLL(POP());
}

void fTUCK(Word* word) {
    (void)word;
    int a = POP();
    int b = POP();
    PUSH(a);
    PUSH(b);
    PUSH(a);
}

void f2DROP(Word* word) {
    (void)word;
    DPOP();
}

void f2SWAP(Word* word) {
    (void)word;
    dint a = DPOP();
    dint b = DPOP();
    DPUSH(a);
    DPUSH(b);
}

void f2DUP(Word* word) {
    (void)word;
    DPUSH(DPEEK(0));
}

void f2OVER(Word* word) {
    (void)word;
    DPUSH(DPEEK(1));
}

void f2ROT(Word* word) {
    (void)word;
    dint c = DPOP();
    dint b = DPOP();
    dint a = DPOP();
    DPUSH(b);
    DPUSH(c);
    DPUSH(a);
}

void fMINUS_2ROT(Word* word) {
    (void)word;
    dint c = DPOP();
    dint b = DPOP();
    dint a = DPOP();
    DPUSH(c);
    DPUSH(a);
    DPUSH(b);
}

void fTO_R(Word* word) {
    (void)word;
    R_PUSH(POP());
}

void fFROM_R(Word* word) {
    (void)word;
    PUSH(R_POP());
}

void fR_FETCH(Word* word) {
    (void)word;
    PUSH(R_PEEK(0));
}

void fI(Word* word) {
    (void)word;
    PUSH(R_PEEK(0));
}

void fJ(Word* word) {
    (void)word;
    PUSH(R_PEEK(2));
}

void f2TO_R(Word* word) {
    (void)word;
    R_DPUSH(DPOP());
}

void f2R_TO(Word* word) {
    (void)word;
    DPUSH(R_DPOP());
}

void f2R_FETCH(Word* word) {
    (void)word;
    DPUSH(R_DPEEK(0));
}

void fRDROP(Word* word) {
    (void)word;
    R_POP();
}

void fCOMMA(Word* word) {
    (void)word;
    comma(POP());
}

void fCCOMMA(Word* word) {
    (void)word;
    c_comma(POP());
}

void fHERE(Word* word) {
    (void)word;
    PUSH(here());
}

void fLATEST(Word* word) {
    (void)word;
    Word* latest_word = latest();
    PUSH(latest_word == NULL ? 0 : word_xt(latest_word));
}

void fFIND(Word* word) {
    (void)word;
    int addr = POP();
    const char* cname = mem_ptr(addr);
    int len = (uchar)cname[0];
    const char* name = cname + 1;
    Word* found_word = find_word(name, len);
    if (found_word == NULL) {
        PUSH(addr);
        PUSH(0);
    }
    else {
        PUSH(word_xt(found_word));
        if (found_word->immediate) {
            PUSH(1);
        }
        else {
            PUSH(-1);
        }
    }
}

void fTO_BODY(Word* word) {
    (void)word;
    int addr = POP();
    Word* w = (Word*)mem_ptr(addr);
    PUSH(w->param);
}

void fALIGN(Word* word) {
    (void)word;
    align();
}

void fALIGNED(Word* word) {
    (void)word;
    PUSH(ALIGN(POP(), CELL_SZ));
}

void fALLOT(Word* word) {
    (void)word;
    allot(POP());
}

void fUNUSED(Word* word) {
    (void)word;
    PUSH(unused());
}

void fMARKER(Word* word) {
    (void)word;
    int save_latest = word_xt(latest());
    int save_here = here();
    // TODO: save word lists
    parse_create(0, fXMARKER);
    comma(save_latest);
    comma(save_here);
}

void fXMARKER(Word* word) {
    int* param_ptr = (int*)mem_ptr(word->param);
    int save_latest = *param_ptr++;
    int save_here = *param_ptr++;
    while (vm.words != NULL && word_xt(vm.words) != save_latest) {
        Word* w = vm.words;
        DL_DELETE(vm.words, w);
    }
    set_here(save_here);
    delete_included_paths(&vm.included_files);
}

void fWORD(Word* word) {
    (void)word;
    char delimiter = (char)POP();
    int len;
    const char* name = parse_word(delimiter, &len);
    const char* cname = add_counted_str(name, len);
    PUSH(mem_addr(cname));
}

void fPARSE(Word* word) {
    (void)word;
    char delimiter = (char)POP();
    int len;
    const char* name = parse_word(delimiter, &len);
    PUSH(mem_addr(name));
    PUSH(len);
}

void fPARSE_NAME(Word* word) {
    (void)word;
    int len;
    const char* name = parse_word(BL, &len);
    PUSH(mem_addr(name));
    PUSH(len);
}

void fPARSE_WORD(Word* word) {
    fPARSE_NAME(word);
}

void fCHAR(Word* word) {
    (void)word;
    int len;
    const char* name = parse_word(BL, &len);
    if (len <= 0) {
        die("Missing character");
    }
    PUSH((uchar)name[0]);
}

void fBRACKET_CHAR(Word* word) {
    fCHAR(word);
    comma(xtXLITERAL);
    comma(POP());
}

void fDPL(Word* word) {
    (void)word;
    PUSH(mem_addr(&vm.user->dpl));
}

void fNUMBERQ(Word* word) {
    (void)word;
    f_number_q();
}

void fNUMBER(Word* word) {
    (void)word;
    f_number();
}

void fTO_NUMBER(Word* word) {
    (void)word;
    f_to_number();
}

void fCONVERT(Word* word) {
    (void)word;
    f_convert();
}

void fTO_IN(Word* word) {
    (void)word;
    InputBuffer* ib = get_current_buffer();
    PUSH(mem_addr(&ib->pos));
}

void fNR_IN(Word* word) {
    (void)word;
    InputBuffer* ib = get_current_buffer();
    PUSH(mem_addr(&ib->size));
}

void fSOURCE(Word* word) {
    (void)word;
    InputBuffer* ib = get_current_buffer();
    PUSH(mem_addr(ib->source));
    PUSH(ib->size);
}

void fSOURCE_ID(Word* word) {
    (void)word;
    InputBuffer* ib = get_current_buffer();
    if (ib->fp == NULL) {
        PUSH(-1);       // string input
    }
    else if (ib->fp == stdin) {
        PUSH(0);        // stdin input
    }
    else if (ib->file_id > 0) {
        PUSH(ib->file_id);  // file input with ID
    }
    else {
        PUSH(fileno(ib->fp)); // file input via FILE* pointer
    }
}

void fTIB(Word* word) {
    (void)word;
    InputBuffer* ib = get_current_buffer();
    PUSH(mem_addr(ib->source));
}

void fNRTIB(Word* word) {
    (void)word;
    InputBuffer* ib = get_current_buffer();
    PUSH(mem_addr(&ib->size));
}

void fREFILL(Word* word) {
    (void)word;
    if (refill_buffer()) { // got next line
        PUSH(F_TRUE);
    }
    else {
        PUSH(F_FALSE);      // no more input
    }
}

static int f_accept(char* buffer, int max_size) {
    if (fgets(buffer, max_size, stdin)) {
        int len = (int)strlen(buffer);
        while (len > 0 &&
                (buffer[len - 1] == '\n' || buffer[len - 1] == '\r')) {
            buffer[len - 1] = '\0'; // remove newline
            len--;
        }
        return len;
    }
    else {
        return 0; // no input
    }
}

void fACCEPT(Word* word) {
    (void)word;
    int max_size = POP();
    char* buffer = mem_ptr(POP());
    int len = f_accept(buffer, max_size);
    PUSH(len);
}

void fEXPECT(Word* word) {
    fACCEPT(word);
    vm.user->span = POP();  // save length of input line in SPAN
}

void fSPAN(Word* word) {
    (void)word;
    PUSH(mem_addr(&vm.user->span));
}

void fSAVE_INPUT(Word* word) {
    (void)word;
    InputBuffer* ib = get_current_buffer();

    // PUSH state
    DPUSH(ib->file_offset);
    PUSH(ib->pos);
    PUSH(ib->size);
    PUSH(ib->blk);
    PUSH(vm.user->input_depth);
    PUSH(6);
}

void fRESTORE_INPUT(Word* word) {
    (void)word;
    int count = POP();
    if (count < 0 || count > DEPTH()) {
        die("Invalid RESTORE-INPUT state");
    }
    if (count != 6) {
        while (count-- > 0) {
            (void)POP();
        }
        PUSH(F_TRUE);   // true indicates error
        return;
    }

    int input_depth = POP();
    int BLK = POP();
    int size = POP();
    int pos = POP();
    dint file_offset = DPOP();

    if (input_depth != vm.user->input_depth || vm.user->input_depth == 0) {
        PUSH(F_TRUE);   // true indicates error
        return;
    }

    InputBuffer* ib = get_current_buffer();
    if (ib->fp != NULL && fileno(ib->fp) > 0) { // not for stdin
        if (fseek(ib->fp, (long)file_offset, SEEK_SET) != 0 ||
                !refill_buffer()) {
            PUSH(F_TRUE);   // true indicates error
            return;
        }
    }

    ib->pos = pos;
    ib->size = size;
    ib->blk = BLK;
    PUSH(F_FALSE);  // false indicates success
}

void fQUERY(Word* word) {
    (void)word;
    InputBuffer* ib = get_current_buffer();
    int len = f_accept(ib->buffer, BUFFER_SZ);
    ib->size = len;
    ib->pos = 0;
}

void fTYPE(Word* word) {
    (void)word;
    int len = POP();
    int addr = POP();
    char* str = (char*)mem_ptr(addr);
    print_string(str, len);
}

void fEMIT(Word* word) {
    (void)word;
    char c = (char)POP();
    print_char(c);
}

void fCR(Word* word) {
    (void)word;
    print_char(CR);
}

void fSPACE(Word* word) {
    (void)word;
    print_char(BL);
}

void fSPACES(Word* word) {
    (void)word;
    int n = POP();
    for (int i = 0; i < n; i++) {
        print_char(BL);
    }
}

void fLESS_NUMBER_SIGN(Word* word) {
    (void)word;
    numout_start();
}

void fNUMBER_SIGN(Word* word) {
    (void)word;
    udint n = (udint)DPOP();
    numout_convert_digit(&n, vm.user->base);
    DPUSH(n);
}

void fNUMBER_SIGN_S(Word* word) {
    (void)word;
    udint n = (udint)DPOP();
    numout_convert_all_digits(&n, vm.user->base);
    DPUSH(n);
}

void fHOLD(Word* word) {
    (void)word;
    char c = (char)POP();
    numout_add_char(c);
}

void fHOLDS(Word* word) {
    (void)word;
    int len = POP();
    char* str = mem_ptr(POP());
    numout_add_string(str, len);
}

void fSIGN(Word* word) {
    (void)word;
    int n = POP();
    numout_add_sign(n);
}

void fNUMBER_SIGN_GREATER(Word* word) {
    (void)word;
    DPOP();   // discard number
    int len;
    const char* str = numout_finish(&len);
    PUSH(mem_addr(str));
    PUSH(len);
}

void fDOT(Word* word) {
    (void)word;
    int value = POP();
    print_number_space(value);
}

void fQ(Word* word) {
    (void)word;
    int value = PEEK(0);
    print_number_space(value);
}

void fD_DOT(Word* word) {
    (void)word;
    dint value = DPOP();
    print_number_space(value);
}

void fD_DOT_R(Word* word) {
    (void)word;
    int width = POP();
    dint value = DPOP();
    print_number_width(value, width);
}

void fU_DOT(Word* word) {
    (void)word;
    uint value = (uint)POP();
    print_unsigned_number_space(value);
}

void fDOT_R(Word* word) {
    (void)word;
    int width = POP();
    int value = POP();
    print_number_width(value, width);
}

void fU_DOT_R(Word* word) {
    (void)word;
    int width = POP();
    uint value = (uint)POP();
    print_unsigned_number_width(value, width);
}

void fTRACE(Word* word) {
    (void)word;
    PUSH(mem_addr(&vm.user->trace));
}

void fINTERPRET_NEXT(Word* word) {
    (void)word;

    dint value = 0;
    double fvalue = 0.0;
    bool is_double = false;

    // search local variables
    VarName* found_local = locals_find_name(&vm.locals.names, vm.next_word,
                                            vm.next_word_len);
    if (found_local != NULL) {
        if (vm.user->state == STATE_COMPILE) {
            comma(xtXLITERAL);
            comma(found_local->index);
            comma(xtXGET_LOCAL);

            vm.pending_xt = xtQUIT_NEXT;
        }
        else {
            error(ErrorInterpretingACompileOnlyWord,
                  "%.*s", vm.next_word_len, vm.next_word);
        }
        return;
    }

    // search dictionary
    Word* found_word = find_word(vm.next_word, vm.next_word_len);
    if (found_word != NULL) {
        int xt = word_xt(found_word);
        if (vm.user->state == STATE_COMPILE && !found_word->immediate) {
            // compile
            comma(xt);

            vm.pending_xt = xtQUIT_NEXT;
        }
        else {
            // create continuation to schedule execution
            vm.interpret_continuation[0] = xtQUIT_NEXT;
            vm.ip = vm.interpret_continuation;

            vm.pending_xt = xt;
        }
        return;
    }

    // parse integer
    if (parse_number(vm.next_word, vm.next_word_len, &is_double, &value)) {
        if (is_double) {
            // double number
            if (vm.user->state == STATE_COMPILE) {
                comma(xtX2LITERAL);
                dcomma(value);
            }
            else {
                DPUSH(value);
            }
        }
        else {
            // single number
            if (vm.user->state == STATE_COMPILE) {
                comma(xtXLITERAL);
                comma((int)value);
            }
            else {
                PUSH((int)value);
            }
        }
        vm.pending_xt = xtQUIT_NEXT;
        return;
    }

    // parse float
    if (parse_float(vm.next_word, vm.next_word_len, true, &fvalue)) {
        if (vm.user->state == STATE_COMPILE) {
            comma(xtXFLOAT);
            f_comma(fvalue);
        }
        else {
            F_PUSH(fvalue);
        }
        vm.pending_xt = xtQUIT_NEXT;
        return;
    }

    die("Undefined word: %.*s", vm.next_word_len, vm.next_word);
    return;
}

void fEVALUATE(Word* word) {
    (void)word;
    int len = POP();
    char* str = mem_ptr(POP());
    f_evaluate(str, len);
}

void fEXECUTE(Word* word) {
    (void)word;
    int xt = POP();
    vm.pending_xt = xt;
}

void fEXIT(Word* word) {
    (void)word;
    if (XT_DEPTH() <= 0) {
        vm.running = false;
    }
    else {
        f_leave_func();  // leave the current stack frame and return to caller
    }
}

void fSTATE(Word* word) {
    (void)word;
    PUSH(mem_addr(&vm.user->state));
}

void fCOLON(Word* word) {
    (void)word;
    if (CS_DEPTH() > 0) {
        die("Compiler nesting");
    }

    locals_clear(&vm.locals);   // clear locals

    // enter colon to stack
    ControlStackElem elem;
    elem.type = POS_COLON_START;
    elem.ptr = NULL; // ptr not used
    CS_PUSH(elem);

    // create a new word in the dictionary and change compile state
    Word* new_word = parse_create(0, fDOCOL);
    new_word->smudge = true;

    vm.user->state = STATE_COMPILE;
}

void fCOLON_NONAME(Word* word) {
    (void)word;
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
    Word* new_word = add_word("", 0, F_HIDDEN, fDOCOL);
    new_word->smudge = true;
    PUSH(word_xt(new_word));

    vm.user->state = STATE_COMPILE;
}

void fSEMICOLON(Word* word) {
    (void)word;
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

void fDOCOL(Word* word) {
    (void)word;
    f_enter_func(word->param);  // enter a stack frame, jump to the DOES> code
}

void fL_BRACKET(Word* word) {
    (void)word;
    vm.user->state = STATE_INTERPRET;
}

void fR_BRACKET(Word* word) {
    (void)word;
    vm.user->state = STATE_COMPILE;
}

void fTICK(Word* word) {
    (void)word;
    int len;
    const char* name = parse_word(BL, &len);
    if (len <= 0) {
        die("No word found");
    }
    Word* found_word = find_word(name, len);
    if (found_word == NULL) {
        die("Undefined word: %.*s", len, name);
    }
    PUSH(word_xt(found_word));
}

void fBRACKET_TICK(Word* word) {
    fTICK(word);
    comma(xtXLITERAL);
    comma(POP());
}

void fCREATE(Word* word) {
    (void)word;
    parse_create(0, fXDOVAR);
}

void fVARIABLE(Word* word) {
    (void)word;
    parse_create(0, fXDOVAR);
    comma(0); // allocate space for variable (1 cell)
}

void f2VARIABLE(Word* word) {
    (void)word;
    parse_create(0, fXDOVAR);
    dcomma(0); // allocate space for variable (2 cells)
}

void fFVARIABLE(Word* word) {
    (void)word;
    parse_create(0, fXDOVAR);
    f_comma(0.0); // allocate space for variable (1 float)
}

void fBUFFER_COLON(Word* word) {
    (void)word;
    int size = POP();
    parse_create(0, fXDOVAR);
    alloc_bot(size, CELL_SZ);
}

void fXDOVAR(Word* word) {
    PUSH(word->param);
}

void fCONSTANT(Word* word) {
    (void)word;
    int value = POP();
    parse_create(0, fXDOCONST);
    comma(value);
}

void f2CONSTANT(Word* word) {
    (void)word;
    dint value = DPOP();
    parse_create(0, fXDO2CONST);
    dcomma(value);
}

void fFCONSTANT(Word* word) {
    (void)word;
    double value = F_POP();
    parse_create(0, fXDOFCONST);
    f_comma(value);
}

void fXDOCONST(Word* word) {
    PUSH(*((int*)mem_ptr(word->param)));
}

void fXDO2CONST(Word* word) {
    DPUSH(*((dint*)mem_ptr(word->param)));
}

void fXDOFCONST(Word* word) {
    double value;
    memcpy(&value, mem_ptr(word->param), sizeof(double));
    F_PUSH(value);
}

void fVALUE(Word* word) {
    (void)word;
    int value = POP();
    parse_create(0, fXDOCONST);
    latest()->assignable = true;
    comma(value);
}

void f2VALUE(Word* word) {
    (void)word;
    dint value = DPOP();
    parse_create(0, fXDO2CONST);
    latest()->assignable = true;
    dcomma(value);
}

void fFVALUE(Word* word) {
    (void)word;
    double value = F_POP();
    parse_create(0, fXDOFCONST);
    latest()->assignable = true;
    f_comma(value);
}

void fTO(Word* word) {
    (void)word;
    int len;
    const char* name = parse_word(BL, &len);
    if (len <= 0) {
        die("Missing word name");
    }

    VarName* var = locals_find_name(&vm.locals.names, name, len);
    if (var != NULL) { // local found
        if (vm.user->state == STATE_COMPILE) {
            comma(xtXLITERAL);
            comma(var->index);
            comma(xtXSET_LOCAL);
        }
        else {
            error(ErrorInterpretingACompileOnlyWord, "%.*s", len, name);
        }
        return;
    }

    Word* found_word = find_word(name, len);
    if (!found_word) {
        die("Undefined word: %.*s", len, name);
    }
    if (!found_word->assignable) {
        die("TO requires a VALUE, 2VALUE or FVALUE");
    }

    if (found_word->code == fXDOCONST) {
        // single cell value
        if (vm.user->state == STATE_COMPILE) {
            comma(xtXLITERAL);
            comma(found_word->param);
            comma(xtSTORE);
        }
        else {
            store(found_word->param, POP());
        }
    }
    else if (found_word->code == fXDO2CONST) {
        // double cell value
        if (vm.user->state == STATE_COMPILE) {
            comma(xtXLITERAL);
            comma(found_word->param);
            comma(xt2STORE);
        }
        else {
            dstore(found_word->param, DPOP());
        }
    }
    else if (found_word->code == fXDOFCONST) {
        // float value
        if (vm.user->state == STATE_COMPILE) {
            comma(xtXLITERAL);
            comma(found_word->param);
            comma(xtF_STORE);
        }
        else {
            fstore(found_word->param, F_POP());
        }
    }
    else {
        die("TO requires a VALUE, 2VALUE or FVALUE");
    }
}

void fLITERAL(Word* word) {
    (void)word;
    int value = POP();
    comma(xtXLITERAL);
    comma(value);
}

void fXLITERAL(Word* word) {
    (void)word;
    int value = *vm.ip++;
    PUSH(value);
}

void f2LITERAL(Word* word) {
    (void)word;
    dint value = DPOP();
    comma(xtX2LITERAL);
    dcomma(value);
}

void fX2LITERAL(Word* word) {
    (void)word;
    dint value = *(dint*)vm.ip;
    vm.ip = (int*)((char*)vm.ip + DCELL_SZ);
    DPUSH(value);
}

void fFLITERAL(Word* word) {
    (void)word;
    double value = F_POP();
    comma(xtXFLOAT);
    f_comma(value);
}

void fXFLOAT(Word* word) {
    (void)word;
    double value;
    memcpy(&value, vm.ip, sizeof(double));
    vm.ip = (int*)((char*)vm.ip + FCELL_SZ);
    F_PUSH(value);
}

/*
: VAR CREATE , DOES> @ ;
10 VAR x
x .
*/

// called while VAR is being compiled
void fDOES(Word* word) {
    (void)word;
    locals_clear(&vm.locals);               // clear locals for DOES>
    comma(xtXDOES_DEFINE);                  // set this word as having DOES>
    // run code starts here: @ EXIT
}

// called while VAR is running, after CREATE and , have executed
void fXDOES_DEFINE(Word* word) {
    (void)word;
    Word* defined_word = latest();
    defined_word->does = mem_addr(vm.ip);   // run-time code starts here
    defined_word->code = fXDOES_RUN;

    vm.pending_xt = xtEXIT;
}

// called when x executes
void fXDOES_RUN(Word* word) {
    (void)word;
    PUSH(word->param);                      // PUSH parameter field address
    f_enter_func(
        word->does);               // enter a stack frame, jump to the DOES> code
}

void fPOSTPONE(Word* word) {
    (void)word;
    int len;
    const char* name = parse_word(BL, &len);
    if (len <= 0) {
        die("No word found");
    }

    Word* found_word = find_word(name, len);
    if (found_word == NULL) {
        die("Undefined word: %.*s", len, name);
    }

    if (found_word->immediate) {
        // compile imediate words immediately
        comma(word_xt(found_word));
    }
    else {
        // make code to compile word later
        comma(xtXLITERAL);		// xt of word in stack
        comma(word_xt(found_word));
        comma(xtCOMMA);
    }
}

void fIMMEDIATE(Word* word) {
    (void)word;
    Word* last_word = latest();
    last_word->immediate = true;
}

void fCOMPILE_COMMA(Word* word) {
    (void)word;
    comma(xtCOMMA);
}

void fBRACKET_COMPILE(Word* word) {
    fTICK(word);
    int xt = POP();
    comma(xt);
}

void fDEFER(Word* word) {
    (void)word;
    parse_create(0, fXDEFER);
    comma(xtABORT);
}

void fXDEFER(Word* word) {
    (void)word;
    int xt = fetch(word->param);
    vm.pending_xt = xt;
}

void fDEFER_FETCH(Word* word) {
    (void)word;
    int xt = POP();
    Word* found_word = (Word*)mem_ptr(xt);
    int defer_xt = fetch(found_word->param);
    PUSH(defer_xt);
}

void fDEFER_STORE(Word* word) {
    (void)word;
    int xt_self = POP();
    int xt_action = POP();
    Word* found_word = (Word*)mem_ptr(xt_self);
    store(found_word->param, xt_action);
}

void fACTION_OF(Word* word) {
    fTICK(word);
    int xt = POP();
    Word* found_word = (Word*)mem_ptr(xt);
    if (found_word->code != fXDEFER) {
        die("ACTION-OF requires a DEFER");
    }
    if (vm.user->state == STATE_COMPILE) {
        comma(xtXLITERAL);
        comma(xt);
        comma(xtDEFER_FETCH);
    }
    else {
        int xt_action = fetch(found_word->param);
        PUSH(xt_action);
    }
}

void  fIS(Word* word) {
    fTICK(word);
    int xt = POP();
    Word* found_word = (Word*)mem_ptr(xt);
    if (found_word->code != fXDEFER) {
        die("IS requires a DEFER");
    }
    if (vm.user->state == STATE_COMPILE) {
        comma(xtXLITERAL);
        comma(xt);
        comma(xtDEFER_STORE);
    }
    else {
        int xt_action = POP();
        store(found_word->param, xt_action);
    }
}

void fOPEN_PAREN(Word* word) {
    (void)word;
    while (true) {
        InputBuffer* ib = get_current_buffer();
        if (ib->pos >= ib->size) {
            if (ib->blk > 0 || !refill_buffer()) {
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

void fBACKSLASH(Word* word) {
    (void)word;
    // TODO: skip lines in blocks
    InputBuffer* ib = get_current_buffer();
    if (ib->blk > 0) {
        ib->pos = ALIGN(ib->pos, BLOCK_COLS);
    }
    else {
        while (ib->pos < ib->size && ib->buffer[ib->pos] != '\n') {
            ib->pos++;
        }
    }
}

void fSHEBANG(Word* word) {
    fBACKSLASH(word);
}

void fBRANCH(Word* word) {
    (void)word;
    int offset = *vm.ip++;
    vm.ip += offset;
}

void f0BRANCH(Word* word) {
    (void)word;
    int offset = *vm.ip++;
    if (POP() == 0) {
        vm.ip += offset;
    }
}

static void comma_fwd_jump(int xt_jump, ControlStackEntryType type) {
    if (type != POS_IF_FWD &&
            type != POS_ELSE_FWD &&
            type != POS_WHILE_FWD &&
            type != POS_DO_FWD &&
            type != POS_LEAVE_FWD &&
            type != POS_OF_FWD &&
            type != POS_ENDOF_FWD) {
        die("Invalid control structure for forward jump");
    }

    comma(xt_jump);
    ControlStackElem elem;
    elem.type = type;
    elem.ptr = mem_ptr(here());
    CS_PUSH(elem);
    comma(0);
}

static void resolve_fwd_jump() {
    if (CS_DEPTH() < 1) {
        die("Control structure mismatch");
    }

    ControlStackElem elem = CS_PEEK(0);
    if (elem.type != POS_IF_FWD &&
            elem.type != POS_ELSE_FWD &&
            elem.type != POS_WHILE_FWD &&
            elem.type != POS_DO_FWD &&
            elem.type != POS_LEAVE_FWD &&
            elem.type != POS_OF_FWD &&
            elem.type != POS_ENDOF_FWD) {
        die("Control structure mismatch");
    }
    CS_POP();

    // offset is relative to ip after the operand has been fetched
    int dist = (int)((int*)mem_ptr(here()) - (elem.ptr + 1));
    *elem.ptr = dist;
}

static void mark_target_back_jump(ControlStackEntryType type) {
    if (type != POS_BEGIN_BACK &&
            type != POS_DO_BACK) {
        die("Control structure mismatch");
    }

    ControlStackElem elem;
    elem.type = type;
    elem.ptr = mem_ptr(here());
    CS_PUSH(elem);
}

static void resolve_back_jump(int xt_jump) {
    if (CS_DEPTH() < 1) {
        die("Control structure mismatch");
    }

    ControlStackElem elem = CS_PEEK(0);
    if (elem.type != POS_BEGIN_BACK &&
            elem.type != POS_DO_BACK) {
        die("Control structure mismatch");
    }
    CS_POP();

    comma(xt_jump);
    // offset is relative to ip after the operand has been fetched
    int dist = (int)(elem.ptr - ((int*)mem_ptr(here()) + 1));
    comma(dist);
}

static bool search_resolve_fwd_jump(ControlStackEntryType type1,
                                    ControlStackEntryType type2,
                                    ControlStackEntryType type3
                                   ) {
    ControlStackElem* save_elems = NULL;
    int save_size = 0;
    int save_capacity = 0;
    bool resolved = false;

    while (CS_DEPTH() > 0) {
        ControlStackElem elem = CS_PEEK(0);
        if (elem.type == type1 ||
                elem.type == type2 ||
                elem.type == type3) {
            resolve_fwd_jump();
            resolved = true;
            break;
        }
        else {
            VECTOR_GROW(save_elems, save_size + 1, save_capacity, ControlStackElem);
            save_elems[save_size++] = CS_POP();
        }
    }
    while (save_size > 0) {
        CS_PUSH(save_elems[--save_size]);
    }

    xfree(save_elems);
    return resolved;
}

static bool resolve_all_fwd_jumps(ControlStackEntryType stop,
                                  ControlStackEntryType type1,
                                  ControlStackEntryType type2,
                                  ControlStackEntryType type3
                                 ) {
    bool resolved = false;
    while (CS_DEPTH() > 0) {
        ControlStackElem elem = CS_PEEK(0);
        if (elem.type == stop) {
            CS_POP();      // found the end
            break;
        }
        else if (elem.type == type1 ||
                 elem.type == type2 ||
                 elem.type == type3) {
            resolve_fwd_jump();
            resolved = true;
        }
        else {
            resolved = false;   // other jumps unresolved
            break;
        }
    }

    return resolved;
}

static bool search_resolve_back_jump(int jump_xt,
                                     ControlStackEntryType type1,
                                     ControlStackEntryType type2,
                                     ControlStackEntryType type3
                                    ) {
    ControlStackElem* save_elems = NULL;
    int save_size = 0;
    int save_capacity = 0;
    bool resolved = false;
    while (CS_DEPTH() > 0) {
        ControlStackElem elem = CS_PEEK(0);
        if (elem.type == type1 ||
                elem.type == type2 ||
                elem.type == type3) {
            resolve_back_jump(jump_xt);
            resolved = true;
            break;
        }
        else {
            VECTOR_GROW(save_elems, save_size + 1, save_capacity, ControlStackElem);
            save_elems[save_size++] = CS_POP();
        }
    }
    while (save_size > 0) {
        CS_PUSH(save_elems[--save_size]);
    }

    xfree(save_elems);
    return resolved;
}

void fIF(Word* word) {
    (void)word;
    comma_fwd_jump(xt0BRANCH, POS_IF_FWD);
}

void fELSE(Word* word) {
    (void)word;
    // make forward jump to THEN
    comma_fwd_jump(xtBRANCH, POS_ELSE_FWD);

    // patch forward jump at IF, ELSE or WHILE
    ControlStackElem save_fwd_jump = CS_POP();
    if (!search_resolve_fwd_jump(POS_IF_FWD, POS_ELSE_FWD, POS_WHILE_FWD)) {
        die("Control structure mismatch");
    }
    CS_PUSH(save_fwd_jump);
}

void fTHEN(Word* word) {
    (void)word;
    // patch IF or ELSE or WHILE
    if (!search_resolve_fwd_jump(POS_IF_FWD, POS_ELSE_FWD, POS_WHILE_FWD)) {
        die("Control structure mismatch");
    }
}

void fDO(Word* word) {
    (void)word;
    ControlStackElem elem;
    elem.type = POS_DO_START;
    elem.ptr = NULL;
    CS_PUSH(elem);
    comma_fwd_jump(xtXDO, POS_DO_FWD);
    mark_target_back_jump(POS_DO_BACK);
}

void fXDO(Word* word) {
    (void)word;
    int start = POP();
    int limit = POP();
    R_PUSH(limit);
    R_PUSH(start);
    vm.ip++;
}

void fQUERY_DO(Word* word) {
    (void)word;
    ControlStackElem elem;
    elem.type = POS_DO_START;
    elem.ptr = NULL;
    CS_PUSH(elem);
    comma_fwd_jump(xtXQUERY_DO, POS_DO_FWD);
    mark_target_back_jump(POS_DO_BACK);
}

void fXQUERY_DO(Word* word) {
    (void)word;
    int start = POP();
    int limit = POP();
    if (start != limit) {
        R_PUSH(limit);
        R_PUSH(start);
        vm.ip++;
    }
    else {
        int offset = *vm.ip++;
        vm.ip += offset; // skip loop body
    }
}

static void f_loop_plus_loop(int xt_jump) {
    if (!search_resolve_back_jump(xt_jump, POS_DO_BACK, POS_NONE, POS_NONE)) {
        die("Control structure mismatch");
    }

    if (!resolve_all_fwd_jumps(POS_DO_START, POS_DO_FWD, POS_LEAVE_FWD, POS_NONE)) {
        die("Control structure mismatch");
    }
}

// ANS Forth expects +LOOP to check if the index crossed the boundary
static void f_xloop_step(int step) {
    int old_i = R_POP();
    int limit = R_POP();
    int new_i = old_i + step;
    int old_diff = old_i - limit;

    // crossing code lifted from pforth/Gforth
    // (x^y)<0 is equivalent to (x<0) != (y<0)
    bool crossed =
        (((old_diff ^ (old_diff + step))    // is the limit crossed?
          & (old_diff ^ step))            // is it a wrap-around?
         < 0);

    if (!crossed) {     // loop
        int offset = *vm.ip++;
        vm.ip += offset;
        R_PUSH(limit);
        R_PUSH(new_i);
    }
    else {              // skip
        vm.ip++;
    }
}

void fLOOP(Word* word) {
    (void)word;
    f_loop_plus_loop(xtXLOOP);
}

void fXLOOP(Word* word) {
    (void)word;
    f_xloop_step(1);
}

void fPLUS_LOOP(Word* word) {
    (void)word;
    f_loop_plus_loop(xtXPLUS_LOOP);
}

void fXPLUS_LOOP(Word* word) {
    (void)word;
    int step = POP();
    f_xloop_step(step);
}

void fLEAVE(Word* word) {
    (void)word;
    comma_fwd_jump(xtXLEAVE, POS_LEAVE_FWD);
}

void fXLEAVE(Word* word) {
    (void)word;
    R_POP();                // drop I
    R_POP();                // drop limit
    int offset = *vm.ip++;
    vm.ip += offset;        // jump to end
}

void fUNLOOP(Word* word) {
    (void)word;
    comma(xtXUNLOOP);
}

void fXUNLOOP(Word* word) {
    (void)word;
    R_POP();                // drop I
    R_POP();                // drop limit
}

void fBEGIN(Word* word) {
    (void)word;
    mark_target_back_jump(POS_BEGIN_BACK);
}

void fAGAIN(Word* word) {
    (void)word;
    // resolve jump to BEGIN
    if (!search_resolve_back_jump(xtBRANCH, POS_BEGIN_BACK, POS_NONE, POS_NONE)) {
        die("Control structure mismatch");
    }
}

void fUNTIL(Word* word) {
    (void)word;
    // resolve jump to BEGIN
    if (!search_resolve_back_jump(xt0BRANCH, POS_BEGIN_BACK, POS_NONE, POS_NONE)) {
        die("Control structure mismatch");
    }
}

void fWHILE(Word* word) {
    (void)word;
    comma_fwd_jump(xt0BRANCH, POS_WHILE_FWD);
}

void fREPEAT(Word* word) {
    (void)word;
    // go back in the stack looking for BEGIN (there can be more than one WHILE)
    if (!search_resolve_back_jump(xtBRANCH, POS_BEGIN_BACK, POS_NONE, POS_NONE)) {
        die("Control structure mismatch");
    }

    // fix WHILE
    if (!search_resolve_fwd_jump(POS_WHILE_FWD, POS_IF_FWD, POS_NONE)) {
        die("Control structure mismatch");
    }
}

void fRECURSE(Word* word) {
    (void)word;
    Word* last_word = latest();
    if (last_word == NULL || last_word->code != fDOCOL) {
        die("RECURSE must be used inside a colon definition");
    }
    comma(word_xt(last_word));
}

void fCASE(Word* word) {
    (void)word;
    ControlStackElem elem;
    elem.type = POS_CASE_START;
    elem.ptr = NULL;
    CS_PUSH(elem);
}

void fOF(Word* word) {
    (void)word;
    comma_fwd_jump(xtXOF, POS_OF_FWD);
}

void fXOF(Word* word) {
    (void)word;
    int b = POP();
    int a = POP();
    if (a != b) {
        PUSH(a);                    // keep selector in stack
        int offset = *vm.ip++;
        vm.ip += offset;
    }
    else {
        vm.ip++;    // drop selector and execute code
    }
}

void fENDOF(Word* word) {
    (void)word;
    comma_fwd_jump(xtBRANCH, POS_ENDOF_FWD);    // jump to ENDCASE

    if (!search_resolve_fwd_jump(POS_OF_FWD, POS_NONE, POS_NONE)) {
        die("Control structure mismatch");
    }
}

void fENDCASE(Word* word) {
    (void)word;
    comma(xtDROP);                  // discard selector

    // ignore the status as a CASE without OF has no fwd jumps
    resolve_all_fwd_jumps(POS_CASE_START, POS_ENDOF_FWD, POS_NONE, POS_NONE);
}

void fQUIT(Word* word) {
    (void)word;
    // clear stacks
    int_stack_clear(&vm.data_stack);
    float_stack_clear(&vm.float_stack);
    int_stack_clear(&vm.return_stack);
    ptr_stack_clear(&vm.xt_stack);
    control_stack_clear(&vm.control_stack);
    interpret_stack_clear(&vm.interpret_stack);
    except_stack_clear(&vm.except_stack);
    locals_clear(&vm.locals);

    // clear input buffers
    clear_input();

    // reset STATE
    vm.user->state = STATE_INTERPRET;

    // start QUIT_NEXT continuation
    vm.pending_xt = xtQUIT_NEXT;
}

void fQUIT_NEXT(Word* word) {
    (void)word;
    int min_depth = IS_DEPTH() > 0 ? IS_PEEK(0).input_depth : 0;
    int len;
    const char* next_word = parse_word_to_depth(BL, min_depth, &len);
    if (next_word == NULL) {
        if (IS_DEPTH() > 0) {
            InterpretStackElem frame = IS_POP();
            int next_blk = get_current_buffer()->blk + 1;
            input_pop();
            if (frame.last_blk > 0 && next_blk <= frame.last_blk) {
                frame.next_blk = next_blk + 1;
                IS_PUSH(frame);
                input_push_blk(next_blk);
                vm.pending_xt = xtQUIT_NEXT;
                return;
            }
            vm.ip = frame.ip;
            return;
        }

        vm.running = false;
    }
    else {
        vm.next_word = next_word;
        vm.next_word_len = len;
        if (len <= 0) {
            vm.pending_xt = xtQUIT_NEXT;
        }
        else {
            if (vm.user->trace) {
                print_fmt("\"%.*s\" ", len, next_word);
            }
            vm.pending_xt = xtINTERPRET_NEXT;
        }
    }
}

void fBYE(Word* word) {
    (void)word;
    vm.running = false;
}

void fBLK(Word* word) {
    (void)word;
    InputBuffer* ib = get_current_buffer();
    PUSH(mem_addr(&ib->blk));
}

void fSCR(Word* word) {
    (void)word;
    PUSH(mem_addr(&vm.user->scr));
}

void fBLOCK(Word* word) {
    (void)word;
    int blk = POP();
    if (blk < 1 || blk >= blocks_num_blocks(&vm.user->blocks)) {
        die("Invalid block number: %d", blk);
    }
    Block* block = blocks_get(&vm.user->blocks, blk, true);
    PUSH(mem_addr(block->data));
}

void fBUFFER(Word* word) {
    (void)word;
    int blk = POP();
    if (blk < 1) {  // allow extension of the block file
        die("Invalid block number: %d", blk);
    }
    Block* block = blocks_get(&vm.user->blocks, blk, false);
    PUSH(mem_addr(block->data));
}

void fSAVE_BUFFERS(Word* word) {
    (void)word;
    blocks_save(&vm.user->blocks);
}

void fEMPTY_BUFFERS(Word* word) {
    (void)word;
    blocks_empty(&vm.user->blocks);
}

void fFLUSH(Word* word) {
    (void)word;
    blocks_flush(&vm.user->blocks);
}

void fLOAD(Word* word) {
    (void)word;
    int blk = POP();
    if (blk < 1 || blk >= blocks_num_blocks(&vm.user->blocks)) {
        die("Invalid block number: %d", blk);
    }
    f_load(blk);
}

void fUPDATE(Word* word) {
    (void)word;
    blocks_update(&vm.user->blocks);
}

void fLIST(Word* word) {
    (void)word;
    int blk = POP();
    if (blk < 1 || blk >= blocks_num_blocks(&vm.user->blocks)) {
        die("Invalid block number: %d", blk);
    }
    blocks_list(&vm.user->blocks, blk);
}

void fTHRU(Word* word) {
    (void)word;
    int blk2 = POP();
    int blk1 = POP();
    if (blk1 < 1 || blk1 >= blocks_num_blocks(&vm.user->blocks)) {
        die("Invalid block number: %d", blk1);
    }
    if (blk2 < 1 || blk2 >= blocks_num_blocks(&vm.user->blocks)) {
        die("Invalid block number: %d", blk2);
    }
    if (blk2 < blk1) {
        die("Invalid block range: %d THRU %d", blk1, blk2);
    }
    f_thru(blk1, blk2);
}

void fDPLUS(Word* word) {
    (void)word;
    DPUSH(DPOP() + DPOP());
}

void fDMINUS(Word* word) {
    (void)word;
    dint b = DPOP();
    DPUSH(DPOP() - b);
}

void fD2MULT(Word* word) {
    (void)word;
    DPUSH(DPOP() << 1);
}

void fD2DIV(Word* word) {
    (void)word;
    DPUSH(DPOP() >> 1); // signed shift
}

void fDEQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(DPOP() == DPOP()));
}

void fDDIFFERENT(Word* word) {
    (void)word;
    PUSH(F_BOOL(DPOP() != DPOP()));
}

void fDLESS(Word* word) {
    (void)word;
    dint b = DPOP();
    PUSH(F_BOOL(DPOP() < b));
}

void fDLESS_EQUAL(Word* word) {
    (void)word;
    dint b = DPOP();
    PUSH(F_BOOL(DPOP() <= b));
}

void fDGREATER(Word* word) {
    (void)word;
    dint b = DPOP();
    PUSH(F_BOOL(DPOP() > b));
}

void fDGREATER_EQUAL(Word* word) {
    (void)word;
    dint b = DPOP();
    PUSH(F_BOOL(DPOP() >= b));
}

void fDU_LESS(Word* word) {
    (void)word;
    udint b = DPOP();
    PUSH(F_BOOL((udint)DPOP() < b));
}

void fDU_LESS_EQUAL(Word* word) {
    (void)word;
    udint b = DPOP();
    PUSH(F_BOOL((udint)DPOP() <= b));
}

void fDU_GREATER(Word* word) {
    (void)word;
    udint b = DPOP();
    PUSH(F_BOOL((udint)DPOP() > b));
}

void fDU_GREATER_EQUAL(Word* word) {
    (void)word;
    udint b = DPOP();
    PUSH(F_BOOL((udint)DPOP() >= b));
}

void fDZERO_EQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(DPOP() == 0));
}

void fDZERO_DIFFERENT(Word* word) {
    (void)word;
    PUSH(F_BOOL(DPOP() != 0));
}

void fDZERO_LESS(Word* word) {
    (void)word;
    PUSH(F_BOOL(DPOP() < 0));
}

void fDZERO_LESS_EQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(DPOP() <= 0));
}

void fDZERO_GREATER(Word* word) {
    (void)word;
    PUSH(F_BOOL(DPOP() > 0));
}

void fDZERO_GREATER_EQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(DPOP() >= 0));
}

void fD_TO_S(Word* word) {
    (void)word;
    PUSH(DPOP() & 0xFFFFFFFF);
}

void fDABS(Word* word) {
    (void)word;
    dint value = DPOP();
    DPUSH(value < 0 ? -value : value);
}

void fDMAX(Word* word) {
    (void)word;
    dint b = DPOP();
    dint a = DPOP();
    DPUSH(a > b ? a : b);
}

void fDMIN(Word* word) {
    (void)word;
    dint b = DPOP();
    dint a = DPOP();
    DPUSH(a < b ? a : b);
}

void fDNEGATE(Word* word) {
    (void)word;
    DPUSH(-DPOP());
}

void fTHROW(Word* word) {
    (void)word;
    int ec = POP();
    f_throw(ec);
}

void fCATCH(Word* word) {
    (void)word;
    int xt = POP();
    f_catch(xt);
}

void fXCATCH_DONE(Word* word) {
    (void)word;
    ES_POP();           // remove catch frame
    PUSH(ErrorNone);    // signal no-error
    f_leave_func();     // leave the current stack frame and return to caller just after CATCH
}

void fABORT(Word* word) {
    (void)word;
    f_abort(ErrorAbort, "");
}

void fABORT_QUOTE(Word* word) {
    (void)word;
    int len;
    const char* message = parse_word('"', &len);
    if (vm.user->state == STATE_COMPILE) {
        comma(xtXABORT_QUOTE);
        comma(len);
        str_comma(message, len);
    }
    else {
        int ec = POP();
        if (ec != ErrorNone) {
            f_abort(ErrorAbortQuote, "%.*s", len, message);
        }
    }
}

void fXABORT_QUOTE(Word* word) {
    (void)word;
    int len = *vm.ip++;
    const char* message = (char*)vm.ip;
    // allocation was aligned to CELL_SZ
    vm.ip += ALIGN(len + 1, CELL_SZ) / CELL_SZ;
    int ec = POP();
    if (ec != ErrorNone) {
        f_abort(ErrorAbortQuote, "%.*s", len, message);
    }
}

void fAT_XY(Word* word) {
    (void)word;
    int y = POP();
    int x = POP();
    f_at_xy(x, y);
}

void fPAGE(Word* word) {
    (void)word;
    f_page();
}

void fKEY_QUERY(Word* word) {
    (void)word;
    PUSH(F_BOOL(key_available()));
}

void fKEY(Word* word) {
    (void)word;
    int key = get_key();
    PUSH(key);
}

void fEKEY_QUERY(Word* word) {
    (void)word;
    PUSH(F_BOOL(key_available()));
}

void fEKEY(Word* word) {
    (void)word;
    uint32_t ekey = get_ekey();
    PUSH(ekey);
}

void fEKEY_TO_CHAR(Word* word) {
    (void)word;
    uint32_t ekey = POP();
    int c = ekey_to_char(ekey);
    if (c == 0) {
        PUSH(ekey);
        PUSH(F_FALSE);
    }
    else {
        PUSH(c);
        PUSH(F_TRUE);
    }
}

void fEKEY_TO_FKEY(Word* word) {
    (void)word;
    uint32_t ekey = POP();
    int fkey = ekey_to_fkey(ekey);
    if (fkey == 0) {
        PUSH(ekey);
        PUSH(F_FALSE);
    }
    else {
        PUSH(fkey);
        PUSH(F_TRUE);
    }
}

void fEMIT_QUERY(Word* word) {
    (void)word;
    PUSH(F_TRUE);  // STDOUT is always ready for emitting
}

void fK_ALT_MASK(Word* word) {
    (void)word;
    PUSH(KMOD_ALT);
}

void fK_CTRL_MASK(Word* word) {
    (void)word;
    PUSH(KMOD_CTRL);
}

void fK_SHIFT_MASK(Word* word) {
    (void)word;
    PUSH(KMOD_SHIFT);
}

void fK_UP(Word* word) {
    (void)word;
    PUSH(KEY_UP);
}

void fK_DOWN(Word* word) {
    (void)word;
    PUSH(KEY_DOWN);
}

void fK_LEFT(Word* word) {
    (void)word;
    PUSH(KEY_LEFT);
}

void fK_RIGHT(Word* word) {
    (void)word;
    PUSH(KEY_RIGHT);
}

void fK_HOME(Word* word) {
    (void)word;
    PUSH(KEY_HOME);
}

void fK_END(Word* word) {
    (void)word;
    PUSH(KEY_END);
}

void fK_INSERT(Word* word) {
    (void)word;
    PUSH(KEY_INSERT);
}

void fK_DELETE(Word* word) {
    (void)word;
    PUSH(KEY_DELETE);
}

void fK_PRIOR(Word* word) {
    (void)word;
    PUSH(KEY_PRIOR);
}

void fK_NEXT(Word* word) {
    (void)word;
    PUSH(KEY_NEXT);
}

void fK_F1(Word* word) {
    (void)word;
    PUSH(KEY_F1);
}

void fK_F2(Word* word) {
    (void)word;
    PUSH(KEY_F2);
}

void fK_F3(Word* word) {
    (void)word;
    PUSH(KEY_F3);
}

void fK_F4(Word* word) {
    (void)word;
    PUSH(KEY_F4);
}

void fK_F5(Word* word) {
    (void)word;
    PUSH(KEY_F5);
}

void fK_F6(Word* word) {
    (void)word;
    PUSH(KEY_F6);
}

void fK_F7(Word* word) {
    (void)word;
    PUSH(KEY_F7);
}

void fK_F8(Word* word) {
    (void)word;
    PUSH(KEY_F8);
}

void fK_F9(Word* word) {
    (void)word;
    PUSH(KEY_F9);
}

void fK_F10(Word* word) {
    (void)word;
    PUSH(KEY_F10);
}

void fK_F11(Word* word) {
    (void)word;
    PUSH(KEY_F11);
}

void fK_F12(Word* word) {
    (void)word;
    PUSH(KEY_F12);
}

void fMS(Word* word) {
    (void)word;
    int milliseconds = POP();
    f_ms(milliseconds);
}

void fTIME_DATE(Word* word) {
    (void)word;
    int year, mon, mday, hour, min, sec;
    f_time_date(&year, &mon, &mday, &hour, &min, &sec);
    PUSH(sec);
    PUSH(min);
    PUSH(hour);
    PUSH(mday);
    PUSH(mon);
    PUSH(year);
}

static int field(int offset, int size, bool do_align) {
    if (do_align) {
        offset = ALIGN(offset, CELL_SZ);
    }

    parse_create(0, fXPLUS_FIELD);
    comma(offset);                   // offset of field

    offset += size;

    return offset;                   // new offset
}

void fBEGIN_STRUCTURE(Word* word) {
    (void)word;
    parse_create(0, fXDOCONST);
    int addr = here();              // address to store size of structure
    comma(0);                       // reserve space for size

    PUSH(addr);                     // push address of size
    PUSH(0);                        // initial offset is 0
}

void fPLUS_FIELD(Word* word) {
    (void)word;
    int size = POP();
    int offset = POP();
    offset = field(offset, size, false);
    PUSH(offset);                    // new offset
}

void fXPLUS_FIELD(Word* word) {
    int base_addr = POP();
    int offset = fetch(word->param);
    int field_addr = base_addr + offset;
    PUSH(field_addr);
}

void fCFIELD_COLON(Word* word) {
    (void)word;
    int offset = POP();
    offset = field(offset, CHAR_SZ, false);
    PUSH(offset);                    // new offset
}

void fFIELD_COLON(Word* word) {
    (void)word;
    int offset = POP();
    offset = field(offset, CELL_SZ, true);
    PUSH(offset);                    // new offset
}

void fTWO_FIELD_COLON(Word* word) {
    (void)word;
    int offset = POP();
    offset = field(offset, DCELL_SZ, true);
    PUSH(offset);                    // new offset
}

void fFFIELD_COLON(Word* word) {
    (void)word;
    int offset = POP();
    offset = field(offset, FCELL_SZ, true);
    PUSH(offset);                    // new offset
}

void fSFFIELD_COLON(Word* word) {
    fFFIELD_COLON(word);
}

void fDFFIELD_COLON(Word* word) {
    fFFIELD_COLON(word);
}

void fEND_STRUCTURE(Word* word) {
    (void)word;
    int offset = POP();
    int addr = POP();
    store(addr, offset); // store size of structure
}

void fR_O(Word* word) {
    (void)word;
    PUSH(R_O);
}

void fW_O(Word* word) {
    (void)word;
    PUSH(W_O);
}

void fR_W(Word* word) {
    (void)word;
    PUSH(R_W);
}

void fBIN(Word* word) {
    (void)word;
    // no-op, all files opened in binary mode
}

void fCREATE_FILE(Word* word) {
    (void)word;
    int mode = POP();
    int len = POP();
    const char* path = (char*)mem_ptr(POP());
    int ec = ErrorNone;
    File* file = files_create(&vm.files, path, len, mode, &ec);
    if (file == NULL) {
        PUSH(0);
        PUSH(ec);
    }
    else {
        PUSH(file->id);
        PUSH(0);
    }
}

void fOPEN_FILE(Word* word) {
    (void)word;
    int mode = POP();
    int len = POP();
    const char* path = (char*)mem_ptr(POP());
    int ec = ErrorNone;
    File* file = files_open(&vm.files, path, len, mode, &ec);
    if (file == NULL) {
        PUSH(0);
        PUSH(ec);
    }
    else {
        PUSH(file->id);
        PUSH(0);
    }
}

void fREAD_FILE(Word* word) {
    (void)word;
    int file_id = POP();
    int len = POP();
    char* buf = (char*)mem_ptr(POP());
    int ec = ErrorNone;
    int bytes_read = files_read_bytes(&vm.files, file_id, buf, len, &ec);
    if (bytes_read < 0) {
        PUSH(0);
        PUSH(ec);
    }
    else {
        PUSH(bytes_read);
        PUSH(0);
    }
}

void fWRITE_FILE(Word* word) {
    (void)word;
    int file_id = POP();
    int len = POP();
    char* buf = (char*)mem_ptr(POP());
    int ec = ErrorNone;
    if (!files_write_bytes(&vm.files, file_id, buf, len, &ec)) {
        PUSH(ec);
    }
    else {
        PUSH(0);
    }
}

void fREAD_LINE(Word* word) {
    (void)word;
    int file_id = POP();
    int len = POP();
    char* buf = (char*)mem_ptr(POP());
    int ec = ErrorNone;
    int ok = false;
    int bytes_read = files_read_line(&vm.files, file_id, buf, len, &ok, &ec);
    if (bytes_read < 0) {
        PUSH(0);
        PUSH(F_FALSE);
        PUSH(ec);
    }
    else {
        PUSH(bytes_read);
        PUSH(F_BOOL(ok));
        PUSH(0);
    }
}

void fWRITE_LINE(Word* word) {
    (void)word;
    (void)word;
    int file_id = POP();
    int len = POP();
    char* buf = (char*)mem_ptr(POP());
    int ec = ErrorNone;
    if (!files_write_line(&vm.files, file_id, buf, len, &ec)) {
        PUSH(ec);
    }
    else {
        PUSH(0);
    }
}

void fFILE_POSITION(Word* word) {
    (void)word;
    int file_id = POP();
    int ec = ErrorNone;
    dint fpos = files_position(&vm.files, file_id, &ec);
    if (fpos < 0) {
        DPUSH(0);
        PUSH(ec);
    }
    else {
        DPUSH(fpos);
        PUSH(0);
    }
}

void fREPOSITION_FILE(Word* word) {
    (void)word;
    int file_id = POP();
    dint fpos = DPOP();
    int ec = ErrorNone;
    files_reposition(&vm.files, file_id, fpos, &ec);
    if (ec != ErrorNone) {
        PUSH(ec);
    }
    else {
        PUSH(0);
    }
}

void fFILE_SIZE(Word* word) {
    (void)word;
    int file_id = POP();
    int ec = ErrorNone;
    dint fpos = files_size(&vm.files, file_id, &ec);
    if (fpos < 0) {
        DPUSH(0);
        PUSH(ec);
    }
    else {
        DPUSH(fpos);
        PUSH(0);
    }
}

void fRESIZE_FILE(Word* word) {
    (void)word;
    int file_id = POP();
    dint fpos = DPOP();
    int ec = ErrorNone;
    if (!files_resize(&vm.files, file_id, fpos, &ec)) {
        PUSH(ec);
    }
    else {
        PUSH(0);
    }
}

void fFLUSH_FILE(Word* word) {
    (void)word;
    int file_id = POP();
    int ec = ErrorNone;
    if (!files_flush(&vm.files, file_id, &ec)) {
        PUSH(ec);
    }
    else {
        PUSH(0);
    }
}

void fCLOSE_FILE(Word* word) {
    (void)word;
    int file_id = POP();
    int ec = ErrorNone;
    if (!files_close(&vm.files, file_id, &ec)) {
        PUSH(ec);
    }
    else {
        PUSH(0);
    }
}

void fDELETE_FILE(Word* word) {
    (void)word;
    int len = POP();
    const char* path = (char*)mem_ptr(POP());
    int ec = ErrorNone;
    if (!file_delete(path, len, &ec)) {
        PUSH(ec);
    }
    else {
        PUSH(0);
    }
}

void fRENAME_FILE(Word* word) {
    (void)word;
    int len2 = POP();
    const char* path2 = (char*)mem_ptr(POP());
    int len1 = POP();
    const char* path1 = (char*)mem_ptr(POP());
    int ec = ErrorNone;
    if (!file_rename(path1, len1, path2, len2, &ec)) {
        PUSH(ec);
    }
    else {
        PUSH(0);
    }
}

void fINCLUDED(Word* word) {
    (void)word;
    int len = POP();
    const char* path = (char*)mem_ptr(POP());
    files_included(&vm.files, &vm.included_files, path, len);
}

void fINCLUDE_FILE(Word* word) {
    (void)word;
    int file_id = POP();
    files_include_file(&vm.files, &vm.included_files, file_id);
}

void fINCLUDE(Word* word) {
    (void)word;
    int len;
    const char* path = parse_word(BL, &len);
    files_included(&vm.files, &vm.included_files, path, len);
}

void fREQUIRE(Word* word) {
    (void)word;
    int len;
    const char* path = parse_word(BL, &len);
    files_required(&vm.files, &vm.included_files, path, len);
}

void fREQUIRED(Word* word) {
    (void)word;
    int len = POP();
    const char* path = (char*)mem_ptr(POP());
    files_required(&vm.files, &vm.included_files, path, len);
}

void fFILE_STATUS(Word* word) {
    (void)word;
    int len = POP();
    const char* path = (char*)mem_ptr(POP());
    int ec = ErrorNone;
    FileStatus status = file_status(path, len, &ec);
    PUSH((int)status);
    PUSH(ec);
}

void fFS_EXISTS(Word* word) {
    (void)word;
    PUSH(FS_EXISTS);
}

void fFS_REGULAR(Word* word) {
    (void)word;
    PUSH(FS_REGULAR);
}

void fFS_DIRECTORY(Word* word) {
    (void)word;
    PUSH(FS_DIRECTORY);
}

void fFS_SYMLINK(Word* word) {
    (void)word;
    PUSH(FS_SYMLINK);
}

void fFS_READABLE(Word* word) {
    (void)word;
    PUSH(FS_READABLE);
}

void fFS_WRITABLE(Word* word) {
    (void)word;
    PUSH(FS_WRITABLE);
}

void fFS_EXECUTABLE(Word* word) {
    (void)word;
    PUSH(FS_EXECUTABLE);
}

void fTO_FLOAT(Word* word) {
    (void)word;
    f_to_float();
}

void fD_TO_F(Word* word) {
    (void)word;
    dint d = DPOP();
    double f = (double)d;
    F_PUSH(f);
}

void fF_TO_D(Word* word) {
    (void)word;
    double f = F_POP();
    dint d = (dint)f;
    DPUSH(d);
}

void fF_STORE(Word* word) {
    (void)word;
    int a = POP();
    fstore(a, F_POP());
}

void fF_FETCH(Word* word) {
    (void)word;
    int a = POP();
    F_PUSH(ffetch(a));
}

void fDF_STORE(Word* word) {
    (void)word;
    int a = POP();
    fstore(a, F_POP());
}

void fDF_FETCH(Word* word) {
    (void)word;
    int a = POP();
    F_PUSH(ffetch(a));
}

void fSF_STORE(Word* word) {
    (void)word;
    int a = POP();
    fstore(a, F_POP());
}

void fSF_FETCH(Word* word) {
    (void)word;
    int a = POP();
    F_PUSH(ffetch(a));
}

void fF_PLUS(Word* word) {
    (void)word;
    F_PUSH(F_POP() + F_POP());
}

void fF_MULT(Word* word) {
    (void)word;
    F_PUSH(F_POP() * F_POP());
}

void fF_MINUS(Word* word) {
    (void)word;
    double b = F_POP();
    F_PUSH(F_POP() - b);
}

void fF_DIV(Word* word) {
    (void)word;
    double b = F_POP();
    F_PUSH(F_POP() / b);
}

void fF_EQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(F_POP() == F_POP()));
}

void fF_DIFFERENT(Word* word) {
    (void)word;
    PUSH(F_BOOL(F_POP() != F_POP()));
}

void fF_LESS(Word* word) {
    (void)word;
    double b = F_POP();
    PUSH(F_BOOL(F_POP() < b));
}

void fF_GREATER(Word* word) {
    (void)word;
    double b = F_POP();
    PUSH(F_BOOL(F_POP() > b));
}

void fF_LESS_EQUAL(Word* word) {
    (void)word;
    double b = F_POP();
    PUSH(F_BOOL(F_POP() <= b));
}

void fF_GREATER_EQUAL(Word* word) {
    (void)word;
    double b = F_POP();
    PUSH(F_BOOL(F_POP() >= b));
}

void fF_ZERO_EQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(F_POP() == 0));
}

void fF_ZERO_DIFFERENT(Word* word) {
    (void)word;
    PUSH(F_BOOL(F_POP() != 0));
}

void fF_ZERO_LESS(Word* word) {
    (void)word;
    PUSH(F_BOOL(F_POP() < 0));
}

void fF_ZERO_GREATER(Word* word) {
    (void)word;
    PUSH(F_BOOL(F_POP() > 0));
}

void fF_ZERO_LESS_EQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(F_POP() <= 0));
}

void fF_ZERO_GREATER_EQUAL(Word* word) {
    (void)word;
    PUSH(F_BOOL(F_POP() >= 0));
}

void fFALIGN(Word* word) {
    (void)word;
    falign();
}

void fFALIGNED(Word* word) {
    (void)word;
    PUSH(ALIGN(POP(), FCELL_SZ));
}

void fDFALIGN(Word* word) {
    (void)word;
    falign();
}

void fDFALIGNED(Word* word) {
    (void)word;
    PUSH(ALIGN(POP(), FCELL_SZ));
}

void fSFALIGN(Word* word) {
    (void)word;
    falign();
}

void fSFALIGNED(Word* word) {
    (void)word;
    PUSH(ALIGN(POP(), FCELL_SZ));
}

void fFDROP(Word* word) {
    (void)word;
    F_POP();
}

void fFSWAP(Word* word) {
    (void)word;
    double a = F_POP();
    double b = F_POP();
    F_PUSH(a);
    F_PUSH(b);
}

void fFDUP(Word* word) {
    (void)word;
    F_PUSH(F_PEEK(0));
}

void fFOVER(Word* word) {
    (void)word;
    F_PUSH(F_PEEK(1));
}

void fFROT(Word* word) {
    (void)word;
    double c = F_POP();
    double b = F_POP();
    double a = F_POP();
    F_PUSH(b);
    F_PUSH(c);
    F_PUSH(a);
}

void fMINUS_FROT(Word* word) {
    (void)word;
    double c = F_POP();
    double b = F_POP();
    double a = F_POP();
    F_PUSH(c);
    F_PUSH(a);
    F_PUSH(b);
}

void fFDEPTH(Word* word) {
    (void)word;
    PUSH(F_DEPTH());
}

void fFLOAT_PLUS(Word* word) {
    (void)word;
    PUSH(POP() + FCELL_SZ);
}

void fFLOATS(Word* word) {
    (void)word;
    PUSH(POP() * FCELL_SZ);
}

void fDFLOAT_PLUS(Word* word) {
    (void)word;
    PUSH(POP() + FCELL_SZ);
}

void fDFLOATS(Word* word) {
    (void)word;
    PUSH(POP() * FCELL_SZ);
}

void fSFLOAT_PLUS(Word* word) {
    (void)word;
    PUSH(POP() + FCELL_SZ);
}

void fSFLOATS(Word* word) {
    (void)word;
    PUSH(POP() * FCELL_SZ);
}

void fFLOOR(Word* word) {
    (void)word;
    F_PUSH(floor(F_POP()));
}

void fFMAX(Word* word) {
    (void)word;
    double b = F_POP();
    double a = F_POP();
    F_PUSH(a > b ? a : b);
}

void fFMIN(Word* word) {
    (void)word;
    double b = F_POP();
    double a = F_POP();
    F_PUSH(a < b ? a : b);
}

void fFNEGATE(Word* word) {
    (void)word;
    F_PUSH(-F_POP());
}

void fFROUND(Word* word) {
    (void)word;
    F_PUSH(round(F_POP()));
}

void fFABS(Word* word) {
    (void)word;
    F_PUSH(fabs(F_POP()));
}

void fREPRESENT(Word* word) {
    (void)word;
    int len = POP();
    char* buf = (char*)mem_ptr(POP());
    double x = F_POP();

    UT_string* digits;
    utstring_new(digits);
    int significant_digits = len;
    int exponent = 0;
    bool is_negative = false;

    f_represent(x, significant_digits, digits, &exponent, &is_negative);
    xassert(utstring_len(digits) <= (size_t)len);
    memcpy(buf, utstring_body(digits), utstring_len(digits));
    memset(buf + utstring_len(digits), BL, len - utstring_len(digits));
    PUSH(exponent);
    PUSH(is_negative ? F_TRUE : F_FALSE);
    PUSH(F_TRUE);

    utstring_free(digits);
}

void fF_STAR_STAR(Word* word) {
    (void)word;
    double e = F_POP();
    F_PUSH(pow(F_POP(), e));
}

void fF_DOT(Word* word) {
    (void)word;
    print_number_fixed(F_POP());
}

void fF_E_DOT(Word* word) {
    (void)word;
    print_number_engineering(F_POP());
}

void fF_S_DOT(Word* word) {
    (void)word;
    print_number_scientific(F_POP());
}

void fS_TO_F(Word* word) {
    (void)word;
    F_PUSH((double)POP());
}

void fF_TO_S(Word* word) {
    (void)word;
    PUSH((int)F_POP());
}

void fFSIN(Word* word) {
    (void)word;
    F_PUSH(sin(F_POP()));
}

void fFCOS(Word* word) {
    (void)word;
    F_PUSH(cos(F_POP()));
}

void fFTAN(Word* word) {
    (void)word;
    F_PUSH(tan(F_POP()));
}

void fFSINH(Word* word) {
    (void)word;
    F_PUSH(sinh(F_POP()));
}

void fFCOSH(Word* word) {
    (void)word;
    F_PUSH(cosh(F_POP()));
}

void fFTANH(Word* word) {
    (void)word;
    F_PUSH(tanh(F_POP()));
}

void fFASIN(Word* word) {
    (void)word;
    F_PUSH(asin(F_POP()));
}

void fFACOS(Word* word) {
    (void)word;
    F_PUSH(acos(F_POP()));
}

void fFATAN(Word* word) {
    (void)word;
    F_PUSH(atan(F_POP()));
}

void fFASINH(Word* word) {
    (void)word;
    F_PUSH(asinh(F_POP()));
}

void fFACOSH(Word* word) {
    (void)word;
    F_PUSH(acosh(F_POP()));
}

void fFATANH(Word* word) {
    (void)word;
    F_PUSH(atanh(F_POP()));
}

void fFATAN2(Word* word) {
    (void)word;
    double b = F_POP();
    F_PUSH(atan2(F_POP(), b));
}

void fFSINCOS(Word* word) {
    (void)word;
    double a = F_POP();
    F_PUSH(sin(a));
    F_PUSH(cos(a));
}

void fFLOG(Word* word) {
    (void)word;
    F_PUSH(log10(F_POP()));
}

void fFALOG(Word* word) {
    (void)word;
    F_PUSH(pow(10.0, F_POP()));
}

void fFEXP(Word* word) {
    (void)word;
    F_PUSH(exp(F_POP()));
}

void fFLN(Word* word) {
    (void)word;
    F_PUSH(log(F_POP()));
}

void fFEXPM1(Word* word) {
    (void)word;
    F_PUSH(expm1(F_POP()));
}

void fFLNP1(Word* word) {
    (void)word;
    F_PUSH(log1p(F_POP()));
}

void fFSQRT(Word* word) {
    (void)word;
    F_PUSH(sqrt(F_POP()));
}

void fFTRUNC(Word* word) {
    (void)word;
    F_PUSH(trunc(F_POP()));
}

void fF_TILDE(Word* word) {
    (void)word;
    double tolerance = F_POP();
    double b = F_POP();
    double a = F_POP();
    PUSH(F_BOOL(f_f_tilde(a, b, tolerance)));
}

void fPRECISION(Word* word) {
    (void)word;
    PUSH(vm.precision);
}

void fSET_PRECISION(Word* word) {
    (void)word;
    uint p = POP();
    if (p < 1) {
        p = 1;
    }
    if (p > MAX_PRECISION) {
        p = MAX_PRECISION;
    }
    vm.precision = p;
}

void fPAREN_LOCAL(Word* word) {
    (void)word;
    int len = POP();
    const char* name = (char*)mem_ptr(POP());
    f_locals_add_name(&vm.locals, name, len, VT_INT, vm.locals.index++);
}

void fLOCALS_BAR(Word* word) {
    (void)word;
    while (true) {
        int len;
        const char* name = parse_word(BL, &len);
        if (len == 0 || (len == 1 && name[0] == '|')) {
            break;  // end of locals
        }
        f_locals_add_name(&vm.locals, name, len, VT_INT, vm.locals.index++);
    }
}

void fLOCALS_BRACKET_COLON(Word* word) {
    (void)word;
    f_locals_parse(&vm.locals);
}

void fLOCALS_BRACKET(Word* word) {
    (void)word;
    f_locals_parse(&vm.locals);
}

void fXGET_LOCAL(Word* word) {
    (void)word;
    int index = POP();
    f_locals_get(&vm.locals, index);
}

void fXSET_LOCAL(Word* word) {
    (void)word;
    int index = POP();
    f_locals_set(&vm.locals, index);
}

void fXW_TO_LOCAL(Word* word) {
    (void)word;
    int value = POP();
    VarValue* vv = varvalue_add(&vm.locals, VT_INT);
    vv->value.n = value;
}

void fXD_TO_LOCAL(Word* word) {
    (void)word;
    dint value = DPOP();
    VarValue* vv = varvalue_add(&vm.locals, VT_DINT);
    vv->value.d = value;
}

void fXF_TO_LOCAL(Word* word) {
    (void)word;
    double value = F_POP();
    VarValue* vv = varvalue_add(&vm.locals, VT_FLOAT);
    vv->value.f = value;
}

//-----------------------------------------------------------------------------

void fAHEAD(Word* word) {
    (void)word;
    comma_fwd_jump(xtBRANCH, POS_IF_FWD);
}

void fDOT_S(Word* word) {
    (void)word;
    int_stack_print(&vm.data_stack, "");
}

void fDOT_RS(Word* word) {
    (void)word;
    int_stack_print(&vm.return_stack, "R:");
}

void fDOT_FS(Word* word) {
    (void)word;
    float_stack_print(&vm.float_stack, "F:");
}

void fWORDS(Word* word) {
    (void)word;
    int width = 0;
    Word* w;
    DL_FOREACH(vm.words, w) {
        if (!w->hidden) {
            int name_len = (int)strlen(w->name);
            if (width + name_len + 1 > MAX_WIDTH) {
                print_char(CR);
                width = 0;
            }
            print_fmt("%s ", w->name);
            width += name_len + 1;
        }
    }
    print_char(CR);
}

void fCOUNT(Word* word) {
    (void)word;
    int addr = POP();
    char* str = (char*)mem_ptr(addr);
    int len = *(uchar*)str;
    PUSH(mem_addr(str + 1));
    PUSH(len);
}

void fXSLITERAL(Word* word) {
    (void)word;
    int len = *vm.ip++;
    const char* str = (char*)vm.ip;
    // allocation was aligned to CELL_SZ
    vm.ip += ALIGN(len + 1, CELL_SZ) / CELL_SZ;
    PUSH(mem_addr(str));
    PUSH(len);
}

void fS_QUOTE(Word* word) {
    (void)word;
    int len;
    const char* str = parse_word('"', &len);
    if (vm.user->state == STATE_COMPILE) {
        comma(xtXSLITERAL);
        comma(len);
        str_comma(str, len);
    }
    else {
        PUSH(mem_addr(add_transient_string(str, len)));
        PUSH(len);
    }
}

void fDOT_QUOTE(Word* word) {
    (void)word;
    int len;
    const char* str = parse_word('"', &len);
    if (vm.user->state == STATE_COMPILE) {
        comma(xtXDOT_QUOTE);
        comma(len);
        str_comma(str, len);
    }
    else {
        print_string(str, len);
    }
}

void fXDOT_QUOTE(Word* word) {
    (void)word;
    int len = *vm.ip++;
    const char* str = (char*)vm.ip;
    // allocation was aligned to CELL_SZ
    vm.ip += ALIGN(len + 1, CELL_SZ) / CELL_SZ;
    print_string(str, len);
}

void fENVIRONMENT_Q(Word* word) {
    (void)word;
    int len = POP();
    const char* query = (char*)mem_ptr(POP());
    f_environment_q(query, len);
}

void fS_BACKSLASH_QUOTE(Word* word) {
    (void)word;
    int len;
    const char* str = parse_backslash_escaped_string(&len);
    if (vm.user->state == STATE_COMPILE) {
        comma(xtXS_BACKSLASH_QUOTE);
        comma(len);
        str_comma(str, len);
    }
    else {
        PUSH(mem_addr(add_transient_string(str, len)));
        PUSH(len);
    }
}

void fXS_BACKSLASH_QUOTE(Word* word) {
    (void)word;
    int len = *vm.ip++;
    const char* str = (char*)vm.ip;
    // allocation was aligned to CELL_SZ
    vm.ip += ALIGN(len + 1, CELL_SZ) / CELL_SZ;
    PUSH(mem_addr(str));
    PUSH(len);
}

void fDUMP(Word* word) {
    (void)word;
    int len = POP();
    int addr = POP();
    f_dump((char*)mem_ptr(addr), addr, len);
}

//-----------------------------------------------------------------------------
// environment queries
//-----------------------------------------------------------------------------
void f_environment_q(const char* query, int len) {
    char* query_str = add_stringz(query, len);
    str_toupper(query_str);
#define IS(s) strcmp(query_str, s) == 0

    if (IS("/COUNTED-STRING")) {
        PUSH(MAX_CSTRING_SZ);
        PUSH(F_TRUE);
    }
    else if (IS("/HOLD")) {
        PUSH(NUMBER_SZ - 1);
        PUSH(F_TRUE);
    }
    else if (IS("/PAD")) {
        PUSH(PAD_SZ);
        PUSH(F_TRUE);
    }
    else if (IS("ADDRESS-UNIT-BITS")) {
        PUSH(CHAR_SZ * 8);
        PUSH(F_TRUE);
    }
    else if (IS("FLOORED")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("MAX-CHAR")) {
        PUSH(CHAR_MAX);
        PUSH(F_TRUE);
    }
    else if (IS("MAX-D")) {
        DPUSH(INT64_MAX);
        PUSH(F_TRUE);
    }
    else if (IS("MAX-N")) {
        PUSH(INT_MAX);
        PUSH(F_TRUE);
    }
    else if (IS("MAX-U")) {
        PUSH(UINT_MAX);
        PUSH(F_TRUE);
    }
    else if (IS("MAX-UD")) {
        DPUSH(UINT64_MAX);
        PUSH(F_TRUE);
    }
    else if (IS("RETURN-STACK-CELLS")) {
        PUSH(F_FALSE);
    }
    else if (IS("STACK-CELLS")) {
        PUSH(F_FALSE);
    }
    else if (IS("CORE")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("CORE-EXT")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("BLOCK")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("BLOCK-EXT")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("DOUBLE")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("DOUBLE-EXT")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("EXCEPTION")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("EXCEPTION-EXT")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("FACILITY")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("FACILITY-EXT")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("FILE")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("FILE-EXT")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("FLOATING")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("FLOATING-EXT")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("FLOATING-STACK")) {
        PUSH(F_FALSE);
    }
    else if (IS("MAX-FLOAT")) {
        F_PUSH(DBL_MAX);
        PUSH(F_TRUE);
    }
    else if (IS("LOCAL")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("LOCAL-EXT")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("#LOCALS")) {
        PUSH(F_FALSE);
    }
    else if (IS("MEMORY")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("TOOLS")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("TOOLS-EXT")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("SEARCH-ORDER")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("SEARCH-ORDER-EXT")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("WORDLISTS")) {
        PUSH(F_FALSE);
    }
    else if (IS("STRING")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else if (IS("STRING-EXT")) {
        PUSH(F_TRUE);
        PUSH(F_TRUE);
    }
    else {
        PUSH(F_FALSE);
    }
#undef IS
}

//-----------------------------------------------------------------------------
// Exceptions
//-----------------------------------------------------------------------------
_Noreturn static void output_error(const char* message,
                                   const char* user_message) {
    fprintf(stderr, "\nError: %s", message);
    if (user_message[0] != '\0') {
        fprintf(stderr, ": %s", user_message);
    }
    fprintf(stderr, "\n");
    exit(EXIT_FAILURE);
}

_Noreturn static void exit_error(int ec, const char* user_message) {
    if (ec == ErrorNone) {
        exit(EXIT_SUCCESS);
    }

    if (ec == ErrorAbort) {
        exit(EXIT_FAILURE);
    }

    if (ec == ErrorAbortQuote) {
        fprintf(stderr, "\nAborted: %s\n", user_message);
        exit(EXIT_FAILURE);
    }

    switch (ec) {
#define X(code, id, message) case code: output_error(message, user_message); break;
#include "errors.def"
#undef X
    default: {
        char msg[PAD_SZ];
        sprintf(msg, "%d", ec);
        output_error(msg, user_message);
        break;
    }
    }
}

void error(int ec, const char* arg_fmt, ...) {
    // collect error message
    va_list args;
    va_start(args, arg_fmt);
    utstring_clear(vm.error_message);
    utstring_printf_va(vm.error_message, arg_fmt, args);
    va_end(args);

    // throw error code; does nothing if ec is 0
    f_throw(ec);
}

void f_throw(int ec) {
    if (ec == 0) {
        return;
    }

    if (ES_DEPTH() < 1) {
        exit_error(ec, utstring_body(vm.error_message));
    }

    // unwind the stacks to the state saved in the exception stack
    ExceptStackElem elem = ES_POP();
    vm.ip = elem.ip;
    vm.data_stack.size = elem.data_stack_depth;
    vm.float_stack.size = elem.float_stack_depth;
    vm.return_stack.size = elem.return_stack_depth;
    vm.xt_stack.size = elem.xt_stack_depth;
    vm.control_stack.size = elem.control_stack_depth;
    vm.interpret_stack.size = elem.interpret_stack_depth;
    vm.locals.size = elem.locals_depth;
    vm.locals.frame = elem.locals_frame;

    // restore input buffers
    while (vm.user->input_depth > elem.input_depth) {
        input_pop();
    }

    PUSH(ec);
}

void f_catch(int xt) {
    // create a new exception frame and push it to the exception stack
    ExceptStackElem elem;
    elem.ip = vm.ip;
    elem.data_stack_depth = vm.data_stack.size;
    elem.float_stack_depth = vm.float_stack.size;
    elem.return_stack_depth = vm.return_stack.size;
    elem.xt_stack_depth = vm.xt_stack.size;
    elem.control_stack_depth = vm.control_stack.size;
    elem.interpret_stack_depth = vm.interpret_stack.size;
    elem.locals_depth = vm.locals.size;
    elem.locals_frame = vm.locals.frame;
    elem.input_depth = vm.user->input_depth;
    ES_PUSH(elem);

    // create a continuation to return to after the CATCH is done
    vm.catch_continuation[0] = xtXCATCH_DONE;

    XT_PUSH(vm.ip);
    vm.ip = vm.catch_continuation;
    vm.pending_xt = xt;
}

void f_abort(int ec, const char* fmt, ...) {
    // collect error message
    va_list args;
    va_start(args, fmt);
    utstring_clear(vm.error_message);
    utstring_printf_va(vm.error_message, fmt, args);
    va_end(args);

    // clear stacks
    int_stack_clear(&vm.data_stack);
    float_stack_clear(&vm.float_stack);
    int_stack_clear(&vm.return_stack);
    ptr_stack_clear(&vm.xt_stack);
    control_stack_clear(&vm.control_stack);
    interpret_stack_clear(&vm.interpret_stack);
    except_stack_clear(&vm.except_stack);
    locals_clear(&vm.locals);

    f_throw(ec);
}

//-----------------------------------------------------------------------------
// main Forth interpreter loop
//-----------------------------------------------------------------------------
void f_run(void) {
    vm.running = true;
    while (vm.running) {
        int xt;
        if (vm.pending_xt != 0) {
            xt = vm.pending_xt;
            vm.pending_xt = 0;
        }
        else if (vm.ip == NULL) {
            break; // no context to return to
        }
        else {
            xt = *vm.ip++;
        }

        xassert(xt != 0);
        Word* word = (Word*)mem_ptr(xt);
        bool trace = vm.user->trace &&
                     word->code != fQUIT_NEXT &&
                     word->code != fINTERPRET_NEXT;
        if (trace) {
            print_fmt("\n>> %s ", word->name);
        }

        word->code(word);

        if (trace) {
            int_stack_print(&vm.data_stack, "");
            print_char(BL);
        }
    }
}

void f_enter_func(int called_ip) {
    XT_PUSH(vm.ip);                  // return address
    vm.ip = (int*)mem_ptr(called_ip);
    locals_enter_frame(&vm.locals);
}

void f_leave_func(void) {
    vm.ip = XT_POP();                // recover return address
    locals_leave_frame(&vm.locals);
}

//-----------------------------------------------------------------------------
// main
//-----------------------------------------------------------------------------
int main(int argc, char* argv[]) {
    init_console_input();
    init_console_output();
    files_init(&vm.files, &vm.included_files);
    locals_init(&vm.locals);

    // init VM
    vm.mem = xcalloc(MEM_SZ, 1);
    vm.mem_bot = 0;
    vm.mem_top = MEM_SZ;
    utstring_new(vm.error_message);

    // define user variables
    vm.user = (User*)alloc_bot(sizeof(User), DCELL_SZ);
    vm.user->base = 10;
    vm.precision = PRECISION;

    // init structures
    blocks_open(&vm.user->blocks);

    // create dictionary
#define X(name, ident, flags) \
    xt##ident = word_xt(add_word(name, (int)strlen(name), flags, f##ident));
#include "words.def"
#undef X

    // init input
    argc--;
    argv++;
    if (argc > 0 && strcmp(argv[0], "-t") == 0) {
        vm.user->trace = true;
        argc--;
        argv++;
    }

    if (argc >= 2 && strcmp(argv[0], "-e") == 0) {
        input_push_str(argv[1], (int)strlen(argv[1]));
        argc -= 2;
        argv += 2;
    }
    else if (argc > 0) {
        input_push_file(argv[0]);
        argc--;
        argv++;
    }
    else  {
        input_push_fh(stdin);
    }

    // execute QUIT
    vm.pending_xt = xtQUIT_NEXT;
    f_run();

    // terminate
    blocks_close(&vm.user->blocks);
    files_cleanup(&vm.files, &vm.included_files);
    locals_cleanup(&vm.locals);

    // free memory
    xfree(vm.mem);
    utstring_free(vm.error_message);
    xfree(vm.data_stack.data);
    xfree(vm.float_stack.data);
    xfree(vm.return_stack.data);
    xfree(vm.xt_stack.data);
    xfree(vm.control_stack.data);
    xfree(vm.interpret_stack.data);
    xfree(vm.except_stack.data);

    return EXIT_SUCCESS;
}
