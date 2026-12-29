//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "utils.h"
#include "utstring.h"
#include <stdio.h>
#include <string.h>

#define BLOCK_SZ    1024
#define NUM_LINES   16
#define NUM_COLS    64
#define BL          ' '

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: blk2txt <block-file> <text-file-base>\n");
        return EXIT_FAILURE;
    }

    const char* input_filename = argv[1];
    const char* output_file_base = argv[2];

    FILE* in_fp = fopen(input_filename, "rb");
    if (in_fp == NULL) {
        die("Open file %s failed", input_filename);
    }

    char block[BLOCK_SZ];
    UT_string* output_filename;
    utstring_new(output_filename);

    // read each block and write to a separate text file
    int block_nr = 0;
    while (fread(block, 1, BLOCK_SZ, in_fp) == BLOCK_SZ) {
        // open output file for this block
        utstring_clear(output_filename);
        utstring_printf(output_filename, "%s-%04d.fth", output_file_base, block_nr);
        FILE* out_fp = fopen(utstring_body(output_filename), "wb");
        if (out_fp == NULL) {
            die("Open file %s failed", utstring_body(output_filename));
        }

        // write text lines to the output file
        for (int line_nr = 0; line_nr < NUM_LINES; ++line_nr) {
            char* line = block + line_nr * NUM_COLS;
            char* end = line + NUM_COLS;
            // trim trailing control characters and spaces
            while (end > line && (*(end - 1) >= 0 && *(end - 1) <= BL)) {
                --end;
            }
            fprintf(out_fp, "%.*s\n", (int)(end - line), line);
        }

        block_nr++;
        fclose(out_fp);
    }

    utstring_free(output_filename);
    fclose(in_fp);
    return EXIT_SUCCESS;
}
