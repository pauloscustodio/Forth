//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "utils.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void die(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    fprintf(stderr, "\nError: ");
    vfprintf(stderr, fmt, args);
    fprintf(stderr, "\n");
    va_end(args);
    exit(EXIT_FAILURE);
}

void* xmalloc_check_(void* p, const char* file, int line_num) {
    if (!p) {
        die("Memory allocation error: file %s, line %d\n",
            file, line_num);
    }
    return p;
}

char* xmalloc_strndup_(const char* str, size_t n) {
    char* p = malloc(n + 1);
    if (!p) {
        return NULL;
    }
    else {
        strncpy(p, str, n);
        p[n] = '\0';
        return p;
    }
}

int case_compare_n(const char* s1, const char* s2, int n) {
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

