//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2027
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include <stdint.h>

typedef unsigned char uchar;
typedef unsigned int uint;
typedef int64_t dint;
typedef uint64_t udint;

#define CHAR_SZ 1
#define CELL_SZ sizeof(int)
#define DCELL_SZ sizeof(dint)
#define FCELL_SZ sizeof(double)

#define ALIGN(x, w) (((x) + (w) - 1) & ~((w) - 1))

_Static_assert(CELL_SZ == 4, "int must be 4 bytes");
_Static_assert(DCELL_SZ == 8, "dint must be 8 bytes");

#define UDINT_MAKE(high, low) (((udint)(high) << 32) | (uint)(low))
#define UDINT_HIGH(d) ((uint)((d) >> 32))
#define UDINT_LOW(d) ((uint)(d))
