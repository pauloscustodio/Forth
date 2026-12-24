//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "tools.h"
#include "user.h"
#include <stdlib.h>

User* user = NULL;

void user_init(void) {
    xassert(user != NULL);
    user->base = 10;
}
