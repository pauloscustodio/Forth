//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2027
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include <stdbool.h>
#include <stdio.h>

#define BLOCKS_FILE     "blocks.dat"
#define BLOCK_SZ        1024
#define BLOCK_ROWS      16
#define BLOCK_COLS      64
#define NUM_BLK_BUFFERS 16

// each block buffer
typedef struct Block {
    int blk;                // block numnber mapped to this buffer, 0 if none
    bool dirty;             // true if needs to be written to file
    char data[BLOCK_SZ];    // block data
} Block;

// list of block buffers
typedef struct Blocks {
    Block buffers[NUM_BLK_BUFFERS]; // all block buffers
    FILE* fp;               // file handle for blocks.fb
    int access_order[NUM_BLK_BUFFERS]; // buffer indices, least to most recent
    int current_blk;        // last block accessed by BLOCK or BUFFER
} Blocks;

void blocks_open(Blocks* blocks);
void blocks_close(Blocks* blocks);
int blocks_num_blocks(Blocks* blocks);
Block* blocks_get(Blocks* blocks, int blk, bool read_from_disk);
void blocks_save(Blocks* blocks);
void blocks_empty(Blocks* blocks);
void blocks_flush(Blocks* blocks);
void blocks_update(Blocks* blocks);
void blocks_list(Blocks* blocks, int blk);
