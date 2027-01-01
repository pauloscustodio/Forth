//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

// assertions
#define xassert(cond) \
    do { \
        if (!(cond)) { \
            die("Assertion failed: %s", #cond); \
        } \
    } while (0)

_Noreturn void die(const char* fmt, ...);

// memory allocation that dies on failure
void* xmalloc_check_(void* p, const char* file, int line_num);
char* xmalloc_strndup_(const char* str, size_t n);

#define XMALLOC_CHECK(type, p)	((type)(xmalloc_check_((p), __FILE__, __LINE__)))

#define xmalloc(size)		XMALLOC_CHECK(void*, malloc(size))
#define xcalloc(count,size)	XMALLOC_CHECK(void*, calloc((count), (size)))
#define xrealloc(p,size)	XMALLOC_CHECK(void*, realloc((p), (size)))
#define xfree(p)			do { free(p); (p) = NULL; } while (0)
#define xstrdup(s)			XMALLOC_CHECK(char*, strdup(s))
#define xstrndup(s, n)		XMALLOC_CHECK(char*, xmalloc_strndup_((s), (n)))

#define xnew(type)			XMALLOC_CHECK(type*, calloc(1, sizeof(type)))


// grow a vector
#define VECTOR_INIT_SIZE    16

#define VECTOR_GROW(ptr, size, capacity, type) \
    do { \
        if ((size) >= (capacity)) { \
            (capacity) = (capacity) ? (capacity) * 2 : VECTOR_INIT_SIZE; \
            (ptr) = xrealloc((ptr), \
                (capacity) * sizeof(type)); \
        } \
    } while (0)

// strings
int case_compare_n(const char* s1, const char* s2, int n);
void str_toupper(char* str);
bool is_space(char c);
bool is_printable(char c);
bool is_digit(char c);
bool is_xdigit(char c);

// Enumerate regular files named <base>-<digits>.fth, in unspecified order.
// The callback's path is valid only for the duration of the call.
// return number of matching files found
typedef void (*NumberedFileCallback)(const char* path, int number,
                                     void* context);
int enumerate_numbered_files(const char* base, NumberedFileCallback callback,
                             void* context);
