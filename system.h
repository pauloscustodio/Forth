//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include <stdbool.h>
#include <stdint.h>

// Modifier masks (high byte)
#define KMOD_SHIFT  0x01000000
#define KMOD_CTRL   0x02000000
#define KMOD_ALT    0x04000000

// Function key codes (low 24 bits)
#define KEY_UP      0x00000200
#define KEY_DOWN    0x00000201
#define KEY_LEFT    0x00000202
#define KEY_RIGHT   0x00000203
#define KEY_HOME    0x00000204
#define KEY_END     0x00000205
#define KEY_INSERT  0x00000206
#define KEY_DELETE  0x00000207
#define KEY_PRIOR   0x00000208
#define KEY_NEXT    0x00000209
#define KEY_F1      0x00000210
#define KEY_F2      0x00000211
#define KEY_F3      0x00000212
#define KEY_F4      0x00000213
#define KEY_F5      0x00000214
#define KEY_F6      0x00000215
#define KEY_F7      0x00000216
#define KEY_F8      0x00000217
#define KEY_F9      0x00000218
#define KEY_F10     0x00000219
#define KEY_F11     0x0000021A
#define KEY_F12     0x0000021B

void init_console_input();
void init_console_output();

// Pack key_code and modifiers into a 32-bit ekey
uint32_t pack_ekey(uint32_t key_code, uint32_t modifiers);

// Unpack ekey into key_code and modifiers
void unpack_ekey(uint32_t ekey, uint32_t* key_code, uint32_t* modifiers);

// Check if key_code is printable ASCII
bool is_printable_char(uint32_t key_code);

// ekey_to_char: returns character code or 0
uint32_t ekey_to_char(uint32_t ekey);

// ekey_to_fkey: returns full function key code with modifiers, or 0
uint32_t ekey_to_fkey(uint32_t ekey);

// Check if a key is available (non-blocking)
bool key_available();

// Platform-specific key reader
int get_key();

// Platform-specific ekey reader
uint32_t get_ekey();

void print_char(char c);
void print_string(const char* str, int len);
void print_fmt(const char* fmt, ...);
void f_at_xy(int x, int y);
void f_page(void);

void f_ms(int milliseconds);
void f_time_date(int* year, int* mon, int* mday, int* hour, int* min, int* sec);

void f_dump(const char* data, int addr, int size);
