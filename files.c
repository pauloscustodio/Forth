//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2027
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "files.h"
#include "forth.h"
#include "utils.h"
#include "utstring.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <io.h>
#define stat_file   _stat
#define access_file _access
#define F_OK        0
#define R_OK        4
#define W_OK        2
#else
#include <unistd.h>
#define stat_file   lstat
#define access_file access
#endif

static File* files_allocate(Files* files) {
    // return an unused empty slot starting ad id 1
    for (int id = 1; id < files->num_files; ++id) {
        if (files->files[id].fp == NULL) {
            files->files[id].id = id;
            return &files->files[id];
        }
    }

    // grow the array and allocate a new slot
    VECTOR_GROW(files->files, files->num_files + 1, files->capacity, File);
    File* file = &files->files[files->num_files++];
    file->path = NULL;
    file->id = files->num_files - 1;
    file->fp = NULL;
    file->last_io_op = IO_NONE;
    file->mode = MODE_NONE;
    file->is_rw = false;
    return file;
}

void files_init(Files* files, IncludedFiles* included_files) {
    files->num_files = 0;
    files->capacity = 0;
    files->files = NULL;

    included_files->num_paths = 0;
    included_files->capacity = 0;
    included_files->paths = NULL;

    // allocate file id 0; it is invalid in Forth
    files_allocate(files);

}

void files_cleanup(Files* files, IncludedFiles* included_files) {
    for (int i = 0; i < files->num_files; ++i) {
        File* file = &files->files[i];
        if (file->fp != NULL) {
            fclose(file->fp);
            file->fp = NULL;
        }
        xfree(file->path);
    }
    xfree(files->files);

    for (int i = 0; i < included_files->num_paths; ++i) {
        xfree(included_files->paths[i]);
    }
    xfree(included_files->paths);
}

File* files_open(Files* files, const char* path, int len, FileMode mode,
                 int* ec
                ) {
    *ec = ErrorNone;
    const char* path_str = add_stringz(path, len);
    const char* mode_str = NULL;
    switch (mode) {
    case R_O:
        mode_str = "rb";
        break;
    case W_O:
        mode_str = "r+b";   // do not truncate file
        break;
    case R_W:
        mode_str = "r+b";
        break;
    default:
        die("Invalid file mode %d", mode);
    }

    File* file = files_allocate(files);
    file->mode = mode;
    file->fp = fopen(path_str, mode_str);
    if (file->fp == NULL && errno == ENOENT &&
            (mode == W_O || mode == R_W)) {
        file->fp = fopen(path_str, "w+b");
    }
    if (file->fp == NULL) {
        *ec = (errno == ENOENT)
              ? ErrorNonExistentFile
              : ErrorOpenFileException;
        return NULL;
    }

    file->path = xstrdup(path_str);
    return file;
}

File* files_create(Files* files, const char* path, int len, FileMode mode,
                   int* ec
                  ) {
    *ec = ErrorNone;
    const char* path_str = add_stringz(path, len);
    const char* mode_str = NULL;
    switch (mode) {
    case R_O:
        mode_str = "w+b";
        break;
    case W_O:
        mode_str = "wb";
        break;
    case R_W:
        mode_str = "w+b";
        break;
    default:
        die("Invalid file mode %d", mode);
    }

    File* file = files_allocate(files);
    file->mode = mode;
    file->fp = fopen(path_str, mode_str);
    if (file->fp == NULL) {
        *ec = (errno == ENOENT)
              ? ErrorNonExistentFile
              : ErrorCreateFileException;
        return NULL;
    }

    file->path = xstrdup(path_str);
    return file;
}

File* files_get(Files* files, int id) {
    if (id <= 0 || id >= files->num_files || files->files[id].fp == NULL) {
        return NULL;
    }
    return &files->files[id];
}

bool files_close(Files* files, int id, int* ec) {
    *ec = ErrorNone;
    File* file = files_get(files, id);
    if (file == NULL) {
        *ec = ErrorCloseFileException;
        return false;
    }

    fclose(file->fp);
    file->fp = NULL;
    xfree(file->path);
    file->path = NULL;
    return true;
}

int files_read_bytes(Files* files, int id, char* buffer, int size, int* ec) {
    *ec = ErrorNone;
    File* file = files_get(files, id);
    if (file == NULL || file->mode == W_O || size <= 0) {
        *ec = ErrorReadFileException;
        return -1;
    }

    if (file->last_io_op != IO_READ) {
        if (fflush(file->fp) != 0) {
            *ec = ErrorFileIOException;
            return -1;
        }
    }
    file->last_io_op = IO_READ;

    int bytes_read = (int)fread(buffer, 1, size, file->fp);
    return bytes_read;
}

int files_read_line(Files* files, int id, char* buffer, int size, int* ok,
                    int* ec) {
    *ok = false;
    *ec = ErrorNone;
    File* file = files_get(files, id);
    if (file == NULL || file->mode == W_O || size < 0) {
        *ec = ErrorReadLineException;
        return -1;
    }

    if (file->last_io_op != IO_READ) {
        if (fflush(file->fp) != 0) {
            *ec = ErrorFileIOException;
            return -1;
        }
    }
    file->last_io_op = IO_READ;

    int p = 0;
    if (size == 0) {
        int c = fgetc(file->fp);
        if (c != EOF) {
            if (ungetc(c, file->fp) == EOF) {
                *ec = ErrorReadLineException;
                return -1;
            }
            *ok = true;
        }
    }
    else {
        while (p < size) {
            int c = fgetc(file->fp);
            if (c == EOF) {
                break;
            }
            *ok = true;
            if (c == '\r') {
                int next_c = fgetc(file->fp);
                if (next_c != '\n' && next_c != EOF &&
                        ungetc(next_c, file->fp) == EOF) {
                    *ec = ErrorReadLineException;
                    return -1;
                }
                break;
            }
            if (c == '\n') {
                break;
            }
            buffer[p++] = (char)c;
        }
    }
    if (ferror(file->fp)) {
        *ok = false;
        *ec = ErrorReadLineException;
        return -1;
    }
    return p;
}

bool files_write_bytes(Files* files, int id, const char* buffer, int size,
                       int* ec) {
    *ec = ErrorNone;
    File* file = files_get(files, id);
    if (file == NULL || file->mode == R_O || size <= 0) {
        *ec = ErrorWriteFileException;
        return false;
    }

    if (file->last_io_op != IO_WRITE) {
        if (fseek(file->fp, 0, SEEK_CUR) != 0) {
            *ec = ErrorFileIOException;
            return false;
        }
    }
    file->last_io_op = IO_WRITE;

    int bytes_written = (int)fwrite(buffer, 1, size, file->fp);
    if (bytes_written != size) {
        *ec = ErrorFileIOException;
        return false;
    }
    return true;
}

bool files_write_line(Files* files, int id, const char* buffer, int size,
                      int* ec) {
    *ec = ErrorNone;
    File* file = files_get(files, id);
    if (file == NULL || file->mode == R_O || size < 0) {
        *ec = ErrorWriteLineException;
        return false;
    }

    if (file->last_io_op != IO_WRITE) {
        if (fseek(file->fp, 0, SEEK_CUR) != 0) {
            *ec = ErrorFileIOException;
            return false;
        }
    }
    file->last_io_op = IO_WRITE;

    int bytes_written = (int)fwrite(buffer, 1, size, file->fp);
    if (bytes_written != size) {
        *ec = ErrorFileIOException;
        return false;
    }
    if (fputc('\n', file->fp) == EOF) {
        *ec = ErrorFileIOException;
        return false;
    }
    return true;
}

dint files_position(Files* files, int id, int* ec) {
    *ec = ErrorNone;
    File* file = files_get(files, id);
    if (file == NULL) {
        *ec = ErrorFilePositionException;
        return -1;
    }

    dint fpos = ftell(file->fp);
    if (fpos == -1L) {
        *ec = ErrorFilePositionException;
        return -1;
    }
    return fpos;
}

void files_reposition(Files* files, int id, dint offset, int* ec) {
    *ec = ErrorNone;
    File* file = files_get(files, id);
    if (file == NULL || offset < 0 || offset > LONG_MAX) {
        *ec = ErrorRepositionFileException;
        return;
    }

    if (fseek(file->fp, (long)offset, SEEK_SET) != 0) {
        *ec = ErrorRepositionFileException;
        return;
    }
}

dint files_size(Files* files, int id, int* ec) {
    *ec = ErrorNone;
    File* file = files_get(files, id);
    if (file == NULL) {
        *ec = ErrorFileSizeException;
        return -1;
    }

    long fpos = ftell(file->fp);
    if (fpos == -1L) {
        *ec = ErrorFileSizeException;
        return -1;
    }
    if (fseek(file->fp, 0, SEEK_END) != 0) {
        *ec = ErrorFileSizeException;
        return -1;
    }
    long size = ftell(file->fp);
    if (size == -1L) {
        *ec = ErrorFileSizeException;
        return -1;
    }
    if (fseek(file->fp, fpos, SEEK_SET) != 0) {
        *ec = ErrorFileSizeException;
        return -1;
    }
    return (dint)size;
}

bool files_resize(Files* files, int id, dint new_size, int* ec) {
    *ec = ErrorNone;
    File* file = files_get(files, id);
    if (file == NULL || file->mode == R_O || new_size < 0) {
        *ec = ErrorResizeFileException;
        return false;
    }
    if (file->last_io_op == IO_WRITE) {
        if (fflush(file->fp) != 0) {
            *ec = ErrorFileIOException;
            return false;
        }
    }
    else {
        if (fseek(file->fp, 0, SEEK_CUR) != 0) {
            *ec = ErrorFileIOException;
            return false;
        }
    }
    file->last_io_op = IO_WRITE;

#ifdef _WIN32
    if (_chsize_s(_fileno(file->fp), new_size) != 0) {
        *ec = ErrorResizeFileException;
        return false;
    }
#else
    if (ftruncate(fileno(file->fp), new_size) != 0) {
        *ec = ErrorResizeFileException;
        return false;
    }
#endif
    return true;
}

void files_include_file(Files* files, IncludedFiles* included_files,
                        int file_id) {
    File* file = files_get(files, file_id);
    if (file == NULL) {
        return;
    }

    add_included_path(included_files, file->path, (int)strlen(file->path));
    input_push_file_id(file_id);
}

void files_included(Files* files, IncludedFiles* included_files,
                    const char* path, int len) {
    int ec;
    File* file = files_open(files, path, len, R_O, &ec);
    if (file == NULL) {
        die("Failed to open included file %.*s", len, path);
    }

    add_included_path(included_files, file->path, (int)strlen(file->path));
    files_include_file(files, included_files, file->id);
}

void files_required(Files* files, IncludedFiles* included_files,
                    const char* path, int len) {
    int ec;
    File* file = files_open(files, path, len, R_O, &ec);
    if (file == NULL) {
        die("Failed to open included file %.*s", len, path);
    }

    if (!is_path_included(included_files, file->path, (int)strlen(file->path))) {
        add_included_path(included_files, file->path, (int)strlen(file->path));
        files_include_file(files, included_files, file->id);
    }
}

void add_included_path(IncludedFiles* included_files, const char* path,
                       int len) {
    if (is_path_included(included_files, path, len)) {
        return; // already included
    }
    VECTOR_GROW(included_files->paths, included_files->num_paths + 1,
                included_files->capacity, char*);
    char* path_copy = xmalloc(len + 1);
    memcpy(path_copy, path, len);
    path_copy[len] = '\0';
    included_files->paths[included_files->num_paths++] = path_copy;
}

bool is_path_included(IncludedFiles* included_files, const char* path,
                      int len) {
    const char* path_str = add_stringz(path, len);
    for (int i = 0; i < included_files->num_paths; ++i) {
        const char* included_path = included_files->paths[i];
        if (strcmp(included_path, path_str) == 0) {
            return true; // already included
        }
    }
    return false;
}

void delete_included_paths(IncludedFiles* included_files) {
    for (int i = 0; i < included_files->num_paths; ++i) {
        xfree(included_files->paths[i]);
    }
    included_files->num_paths = 0;
}

bool file_delete(const char* path, int len, int* ec) {
    *ec = ErrorNone;
    const char* path_str = add_stringz(path, len);
    if (remove(path_str) != 0) {
        *ec = ErrorDeleteFileException;
        return false;
    }
    return true;
}

bool file_rename(const char* path1, int len1, const char* path2, int len2,
                 int* ec) {
    const char* path1_str = add_stringz(path1, len1);
    const char* path2_str = add_stringz(path2, len2);
    *ec = ErrorNone;
    if (rename(path1_str, path2_str) != 0) {
        *ec = ErrorRenameFileException;
        return false;
    }
    return true;
}

bool files_flush(Files* files, int id, int* ec) {
    *ec = ErrorNone;
    File* file = files_get(files, id);
    if (file == NULL) {
        *ec = ErrorFlushFileException;
        return false;
    }

    if (fflush(file->fp) != 0) {
        *ec = ErrorFlushFileException;
        return false;
    }

    return true;
}

static FileStatus file_status_impl(const char* path) {
#ifdef _WIN32
    struct _stat st;
#else
    struct stat st;
#endif
    int flags = 0;

    if (stat_file(path, &st) != 0) {
        return FS_ERROR;
    }

    flags |= FS_EXISTS;

#ifdef _WIN32
    if ((st.st_mode & _S_IFMT) == _S_IFREG) {
        flags |= FS_REGULAR;
    }

    if ((st.st_mode & _S_IFMT) == _S_IFDIR) {
        flags |= FS_DIRECTORY;
    }
#else
    if (S_ISREG(st.st_mode)) {
        flags |= FS_REGULAR;
    }

    if (S_ISDIR(st.st_mode)) {
        flags |= FS_DIRECTORY;
    }

    if (S_ISLNK(st.st_mode)) {
        flags |= FS_SYMLINK;
    }
#endif

    if (access_file(path, R_OK) == 0) {
        flags |= FS_READABLE;
    }

    if (access_file(path, W_OK) == 0) {
        flags |= FS_WRITABLE;
    }

#ifndef _WIN32
    if (access_file(path, X_OK) == 0) {
        flags |= FS_EXECUTABLE;
    }
#endif

    return flags;
}

FileStatus file_status(const char* path, int len, int* ec) {
    *ec = ErrorNone;
    const char* path_str = add_stringz(path, len);
    FileStatus status = file_status_impl(path_str);
    if (status == FS_ERROR) {
        *ec = ErrorFileStatusException;
    }
    return status;
}
