//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "utils.h"
#include <stdio.h>
#include <string.h>

#define BLOCK_SZ    1024
#define NUM_LINES   16
#define NUM_COLS    64
#define BL          ' '

typedef struct {
    char* buffer;
    size_t size;
    size_t capacity;
} BlockBuffer;

char* block_buffer(BlockBuffer* blocks, size_t block_nr) {
    // grow buffer if needed
    size_t needed_size = (block_nr + 1) * BLOCK_SZ;
    if (blocks->capacity < needed_size) {
        blocks->capacity = needed_size;
        blocks->buffer = xrealloc(blocks->buffer, blocks->capacity);
        memset(blocks->buffer + blocks->size, BL, blocks->capacity - blocks->size);
    }
    blocks->size = needed_size;
    return blocks->buffer + block_nr * BLOCK_SZ;
}

void read_file(const char* filename, char* buffer) {
    FILE* fp = fopen(filename, "rb");
    if (fp == NULL) {
        die("Open file %s failed", filename);
    }

    memset(buffer, BL, BLOCK_SZ);
    char line[BLOCK_SZ + 1];
    int line_nr = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (line_nr >= NUM_LINES) {
            die("Too many lines in text file %s", filename);
        }
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[len - 1] = '\0'; // remove newline
            len--;
        }
        if (len > NUM_COLS) {
            die("Line too long in text file %s line %d", filename, line_nr + 1);
        }
        memcpy(buffer + line_nr * NUM_COLS, line, len);
        line_nr++;
    }

    fclose(fp);
    return;
}

void store_entry(const char* path, int number, void* context) {
    BlockBuffer* blocks = (BlockBuffer*)context;
    char* buffer = block_buffer(blocks, number);
    read_file(path, buffer);
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: txt2blk <text-file-base> <block-file>\n");
        return EXIT_FAILURE;
    }
    const char* text_file_base = argv[1];
    const char* block_file = argv[2];

    // enumerate block file names
    BlockBuffer blocks = { 0 };
    int num_files = enumerate_numbered_files(text_file_base, store_entry, &blocks);
    if (num_files == 0) {
        die("No text files found for base %s", text_file_base);
    }

    // write block file
    FILE* fp = fopen(block_file, "wb");
    if (fp == NULL) {
        die("Open file %s failed", block_file);
    }
    size_t written = fwrite(blocks.buffer, 1, blocks.size, fp);
    if (written != (size_t)blocks.size) {
        die("Write file %s failed", block_file);
    }
    fclose(fp);

    xfree(blocks.buffer);
    return 0;
}
