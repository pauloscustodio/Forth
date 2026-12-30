//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "block.h"
#include "forth.h"
#include "utils.h"
#include <string.h>

static bool is_printable(char c) {
    return (c >= 32 && c <= 126);
}

static void init_block(Blocks* blocks, int index, int blk) {
    xassert(index >= 0 && index < NUM_BLK_BUFFERS);
    Block* block = &blocks->buffers[index];
    block->blk = blk;
    block->dirty = false;
    memset(block->data, BL, BLOCK_SZ);
}

static char* get_data(Blocks* blocks, int index) {
    xassert(index >= 0 && index < NUM_BLK_BUFFERS);
    return blocks->buffers[index].data;
}

static FILE* get_file(Blocks* blocks) {
    if (blocks->fp == NULL) {
        blocks->fp = fopen(BLOCKS_FILE, "r+b");
        if (blocks->fp == NULL) {
            // file does not exist, create it
            blocks->fp = fopen(BLOCKS_FILE, "w+b");
            if (blocks->fp == NULL) {
                die("Failed to open or create %s", BLOCKS_FILE);
            }
        }
    }
    return blocks->fp;
}

static int find_buffer_index(Blocks* blocks, int blk) {
    if (blk < 1) {
        die("Invalid block number: %d", blk);
    }

    for (int i = 0; i < NUM_BLK_BUFFERS; ++i) {
        if (blocks->buffers[i].blk == blk) {
            return i;
        }
    }
    return -1;
}

static int find_first_unused(Blocks* blocks) {
    for (int i = 0; i < NUM_BLK_BUFFERS; ++i) {
        if (blocks->buffers[i].blk == 0) {
            return i;
        }
    }
    return -1;
}

static bool seek_block(Blocks* blocks, int blk) {
    if (blk < 1) {
        die("Invalid block number: %d", blk);
    }

    // get the file pointer and seek to the block's position
    FILE* fp = get_file(blocks);
    long fpos = (long)(blk * BLOCK_SZ);
    long endpos = fpos + BLOCK_SZ;

    // check the file length to see if we need to extend it
    if (fseek(fp, 0, SEEK_END) != 0) {
        return false;    // seek failed
    }
    long file_length = ftell(fp);
    if (file_length == -1L) {
        return false;    // tell failed
    }
    if (file_length < endpos) {
        // extend the file with blanks
        if (fseek(fp, 0, SEEK_END) != 0) {
            return false;    // seek failed
        }
        long num_blanks = endpos - file_length;
        for (long i = 0; i < num_blanks; ++i) {
            if (fputc(BL, fp) == EOF) {
                return false;    // write failed
            }
        }
    }

    // seek to the block's position
    if (fseek(fp, fpos, SEEK_SET) != 0) {
        return false;    // seek failed
    }

    return true;    // seek successful
}

static bool write_block(Blocks* blocks, int index) {
    xassert(index >= 0 && index < NUM_BLK_BUFFERS);
    int blk = blocks->buffers[index].blk;
    if (blk < 1) {
        die("Invalid block number: %d", blk);
    }

    if (!seek_block(blocks, blk)) {
        return false;    // seek failed
    }
    FILE* fp = get_file(blocks);
    size_t num_written = fwrite(get_data(blocks, index), 1, BLOCK_SZ, fp);
    if (num_written != BLOCK_SZ) {
        return false;    // write failed
    }
    else {
        return true;
    }
}

static bool read_block(Blocks* blocks, int index, int blk) {
    xassert(index >= 0 && index < NUM_BLK_BUFFERS);
    if (blk < 1) {
        die("Invalid block number: %d", blk);
    }

    // clear with blanks
    init_block(blocks, index, blk);

    if (!seek_block(blocks, blk)) {
        return false;    // seek failed
    }
    FILE* fp = get_file(blocks);
    size_t num_read = fread(get_data(blocks, index), 1, BLOCK_SZ, fp);
    if (ferror(fp)) {
        return false;    // read error
    }
    if (num_read == 0) {
        return false;    // read failed
    }
    else {
        return true;
    }
}

static bool flush_block(Blocks* blocks, int index) {
    xassert(index >= 0 && index < NUM_BLK_BUFFERS);

    if (blocks->buffers[index].blk > 0) {
        if (blocks->buffers[index].dirty) {
            if (!write_block(blocks, index)) {
                return false;    // write failed
            }
        }
        blocks->buffers[index].dirty = false;
    }
    return true;
}

static void mark_most_recent(Blocks* blocks, int index) {
    int pos = 0;
    while (pos < NUM_BLK_BUFFERS && blocks->access_order[pos] != index) {
        ++pos;
    }
    xassert(pos < NUM_BLK_BUFFERS);
    for (; pos < NUM_BLK_BUFFERS - 1; ++pos) {
        blocks->access_order[pos] = blocks->access_order[pos + 1];
    }
    blocks->access_order[NUM_BLK_BUFFERS - 1] = index;
}

void blocks_open(Blocks* blocks) {
    blocks_empty(blocks);
}

void blocks_close(Blocks* blocks) {
    if (blocks->fp) {
        fclose(blocks->fp);
        blocks->fp = NULL;
    }
}

int blocks_num_blocks(Blocks* blocks) {
    FILE* fp = get_file(blocks);
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    int num_blocks = (int)(size / BLOCK_SZ);
    return num_blocks;
}

Block* blocks_get(Blocks* blocks, int blk, bool read_from_disk) {
    if (blk < 1) {
        die("Invalid block number: %d", blk);
    }

    int index = find_buffer_index(blocks, blk);
    if (index < 0) {
        index = find_first_unused(blocks);
        if (index < 0) {
            index = blocks->access_order[0];
            if (!flush_block(blocks, index)) {
                die("Failed to flush block: %d", blocks->buffers[index].blk);
            }
        }
        if (read_from_disk) {
            if (!read_block(blocks, index, blk)) {
                die("Failed to read block: %d", blk);
            }
        }
        else {
            init_block(blocks, index, blk);
        }
    }
    mark_most_recent(blocks, index);
    blocks->current_blk = blk;
    return &blocks->buffers[index];
}

void blocks_save(Blocks* blocks) {
    for (int i = 0; i < NUM_BLK_BUFFERS; ++i) {
        flush_block(blocks, i);
    }
}

void blocks_empty(Blocks* blocks) {
    for (int i = 0; i < NUM_BLK_BUFFERS; ++i) {
        init_block(blocks, i, 0);
        blocks->access_order[i] = i;
    }
}

void blocks_flush(Blocks* blocks) {
    blocks_save(blocks);
    blocks_empty(blocks);
}

void blocks_update(Blocks* blocks) {
    int blk = blocks->current_blk;
    if (blk < 1) {
        return; // no block to update
    }

    Block* block = blocks_get(blocks, blk, false);
    block->dirty = true;
}

void blocks_list(Blocks* blocks, int blk) {
    if (blk < 1) {
        die("Invalid block number: %d", blk);
    }

    vm.user->scr = blk;
    Block* block = blocks_get(blocks, blk, true);
    printf("\nBlock %d\n", blk);
    for (int row = 0; row < BLOCK_ROWS; ++row) {
        printf("%2d  ", row + 1);
        for (int col = 0; col < BLOCK_COLS; ++col) {
            char c = block->data[row * BLOCK_COLS + col];
            if (is_printable(c)) {
                putchar(c);
            }
            else {
                putchar('?');
            }
        }
        putchar('\n');
    }
}

