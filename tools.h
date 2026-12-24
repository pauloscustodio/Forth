//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "dict.h"
#include "forth.h"

#define xassert(cond) \
    do { \
        if (!(cond)) { \
            die("Assertion failed: %s", #cond); \
        } \
    } while (0)

void die(const char* fmt, ...);
