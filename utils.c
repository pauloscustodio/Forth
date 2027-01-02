//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2027
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "utils.h"
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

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

void str_toupper(char* str) {
    for (; *str; ++str) {
        if (*str >= 'a' && *str <= 'z') {
            *str -= 'a' - 'A';
        }
    }
}

// ignore all control characters as spaces
bool is_space(char c) {
    return c >= 0 && c <= 32;
}

bool is_printable(char c) {
    return (c >= 32 && c <= 126);
}

bool is_digit(char c) {
    return (c >= '0' && c <= '9');
}

bool is_xdigit(char c) {
    return is_digit(c) || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}

static int numbered_file_suffix(const char* name, const char* base,
                                int* number) {
    size_t base_len = strlen(base);
    if (strncmp(name, base, base_len) != 0 || name[base_len] != '-') {
        return 0;
    }

    const char* digits = name + base_len + 1;
    const char* end = digits;
    while (*end >= '0' && *end <= '9') {
        ++end;
    }
    if (end == digits) {
        return 0;
    }

    int value = 0;
    while (digits != end) {
        int digit = *digits++ - '0';
        if (value > (INT_MAX - digit) / 10) {
            return -1;
        }
        value = value * 10 + digit;
    }
    *number = value;
    return 1;
}

int enumerate_numbered_files(const char* base, NumberedFileCallback callback,
                             void* context) {
    int num_files = 0;

    if (base == NULL || *base == '\0' || callback == NULL) {
        die("Invalid numbered file enumeration arguments");
    }

    const char* name = base;
    for (const char* p = base; *p; ++p) {
#ifdef _WIN32
        if (*p == '/' || *p == '\\' || (p == base + 1 && *p == ':')) {
#else
        if (*p == '/') {
#endif
            name = p + 1;
        }
    }
    if (*name == '\0') {
        die("Invalid numbered file base: %s", base);
    }

    size_t prefix_len = (size_t)(name - base);
    char* directory;
    if (prefix_len == 0) {
        directory = xstrdup(".");
    }
#ifdef _WIN32
    else if (prefix_len == 2 && base[1] == ':') {
        directory = xmalloc(4);
        memcpy(directory, base, 2);
        memcpy(directory + 2, ".", 2);
    }
#endif
    else {
        directory = xstrndup(base, prefix_len);
    }

#ifdef _WIN32
    size_t dir_len = strlen(directory);
    char* pattern = xmalloc(dir_len + 3);
    memcpy(pattern, directory, dir_len);
    memcpy(pattern + dir_len, "\\*", 3);
    WIN32_FIND_DATAA entry;
    HANDLE handle = FindFirstFileA(pattern, &entry);
    DWORD error = handle == INVALID_HANDLE_VALUE ? GetLastError() : ERROR_SUCCESS;
    free(pattern);
    if (handle == INVALID_HANDLE_VALUE) {
        if (error == ERROR_FILE_NOT_FOUND) {
            free(directory);
            return 0;
        }
        die("Cannot enumerate directory %s (Windows error %lu)", directory,
            (unsigned long)error);
    }
    do {
        if (entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            continue;
        }
        int number;
        int match = numbered_file_suffix(entry.cFileName, name, &number);
        if (match < 0) {
            die("Numbered file suffix out of range: %s", entry.cFileName);
        }
        if (match > 0) {
            size_t len = strlen(entry.cFileName);
            char* path = xmalloc(prefix_len + len + 1);
            memcpy(path, base, prefix_len);
            memcpy(path + prefix_len, entry.cFileName, len + 1);
            callback(path, number, context);
            num_files++;
            free(path);
        }
    }
    while (FindNextFileA(handle, &entry));
    error = GetLastError();
    BOOL closed = FindClose(handle);
    DWORD close_error = closed ? ERROR_SUCCESS : GetLastError();
    if (error != ERROR_NO_MORE_FILES) {
        die("Cannot enumerate directory %s (Windows error %lu)", directory,
            (unsigned long)error);
    }
    if (!closed) {
        die("Cannot close directory %s (Windows error %lu)", directory,
            (unsigned long)close_error);
    }
#else
    DIR* dir = opendir(directory);
    if (dir == NULL) {
        die("Cannot open directory %s: %s", directory, strerror(errno));
    }
    struct dirent* entry;
    for (;;) {
        errno = 0;
        entry = readdir(dir);
        if (entry == NULL) {
            if (errno != 0) {
                die("Cannot enumerate directory %s: %s", directory, strerror(errno));
            }
            break;
        }
        int number;
        int match = numbered_file_suffix(entry->d_name, name, &number);
        if (match == 0) {
            continue;
        }
        size_t len = strlen(entry->d_name);
        char* path = xmalloc(prefix_len + len + 1);
        memcpy(path, base, prefix_len);
        memcpy(path + prefix_len, entry->d_name, len + 1);
        struct stat st;
        if (stat(path, &st) != 0) {
            die("Cannot stat %s: %s", path, strerror(errno));
        }
        if (S_ISREG(st.st_mode)) {
            if (match < 0) {
                die("Numbered file suffix out of range: %s", path);
            }
            callback(path, number, context);
            num_files++;
        }
        free(path);
    }
    if (closedir(dir) != 0) {
        die("Cannot close directory %s: %s", directory, strerror(errno));
    }
#endif
    free(directory);
    return num_files;
}

