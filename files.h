//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "types.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef enum { IO_NONE = 0, IO_READ = 1, IO_WRITE = 2 } IOoperation;
typedef enum { MODE_NONE, R_O, W_O, R_W } FileMode;
typedef enum {
    FS_EXISTS = 0x00000001,
    FS_REGULAR = 0x00000002,
    FS_DIRECTORY = 0x00000004,
    FS_SYMLINK = 0x00000008,
    FS_READABLE = 0x00000010,
    FS_WRITABLE = 0x00000020,
    FS_EXECUTABLE = 0x00000040,
    FS_ERROR = 0x80000000  // high bit for error
} FileStatus;

typedef struct File {
    char* path;                 // file path
    int id;                     // file id
    FILE* fp;                   // file handle
    IOoperation last_io_op;     // read or write
    FileMode mode;              // file mode
    bool is_rw;                 // true if opened for read/write
} File;

typedef struct Files {
    File* files;                // array of open files
    int num_files;              // number of open files
    int capacity;               // capacity of the files array
} Files;

typedef struct IncludedFiles {
    char** paths;               // array of included file paths
    int num_paths;              // number of included files
    int capacity;               // capacity of the paths array
} IncludedFiles;

void files_init(Files* files, IncludedFiles* included_files);
void files_cleanup(Files* files, IncludedFiles* included_files);

File* files_get(Files* files, int id);

File* files_open(Files* files, const char* path, int len, FileMode mode,
                 int* ec);
File* files_create(Files* files, const char* path, int len, FileMode mode,
                   int* ec);
bool files_close(Files* files, int id, int* ec);

int files_read_bytes(Files* files, int id, char* buffer, int size, int* ec);
int files_read_line(Files* files, int id, char* buffer, int size, int* ok,
                    int* ec);
bool files_write_bytes(Files* files, int id, const char* buffer, int size,
                       int* ec);
bool files_write_line(Files* files, int id, const char* buffer, int size,
                      int* ec);

dint files_position(Files* files, int id, int* ec);
void files_reposition(Files* files, int id, dint offset, int* ec);
dint files_size(Files* files, int id, int* ec);
bool files_resize(Files* files, int id, dint new_size, int* ec);
bool files_flush(Files* files, int id, int* ec);

void files_include_file(Files* files, IncludedFiles* included_files,
                        int file_id);
void files_included(Files* files, IncludedFiles* included_files,
                    const char* path, int len);
void files_required(Files* files, IncludedFiles* included_files,
                    const char* path, int len);

void add_included_path(IncludedFiles* included_files, const char* path,
                       int len);
bool is_path_included(IncludedFiles* included_files, const char* path, int len);
void delete_included_paths(IncludedFiles* included_files);

bool file_delete(const char* path, int len, int* ec);
bool file_rename(const char* path1, int len1, const char* path2, int len2,
                 int* ec);
FileStatus file_status(const char* path, int len, int* ec);
