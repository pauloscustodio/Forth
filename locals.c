//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2027
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "forth.h"
#include "locals.h"
#include "utils.h"
#include "utlist.h"
#include <string.h>

VarName* varname_add(VarName** head, const char* name, int len, VarType type,
                     int index) {
    VarName* var = xnew(VarName);
    var->type = type;
    var->name = xstrndup(name, len);
    var->index = index;
    DL_APPEND(*head, var);
    return var;
}

void varname_free(VarName* var) {
    xfree(var->name);
    xfree(var);
}

void varname_free_all(VarName** head) {
    VarName* elem, * tmp;
    DL_FOREACH_SAFE(*head, elem, tmp) {
        DL_DELETE(*head, elem);
        varname_free(elem);
    }
}

VarValue* varvalue_add(Locals* locals, VarType type) {
    VECTOR_GROW(locals->stack, locals->size + 1, locals->capacity, VarValue);
    VarValue* vv = &locals->stack[locals->size++];
    vv->type = type;
    return vv;
}

void locals_init(Locals* locals) {
    locals->stack = NULL;
    locals->size = 0;
    locals->capacity = 0;
    locals->frame = 0;
    locals->index = 0;
    locals->names = NULL;
}

void locals_cleanup(Locals* locals) {
    // free the stack
    xfree(locals->stack);
    locals->stack = NULL;
    locals->capacity = 0;

    locals_clear(locals);
}

void locals_clear(Locals* locals) {
    locals->size = 0;
    locals->frame = 0;
    locals->index = 0;
    varname_free_all(&locals->names);
}

void locals_enter_frame(Locals* locals) {
    VarValue v;
    v.type = VT_FRAME;
    v.value.frame = locals->frame;
    locals->frame = locals->size + 1;
    VECTOR_GROW(locals->stack, locals->size + 1, locals->capacity, VarValue);
    locals->stack[locals->size++] = v;
}

void locals_leave_frame(Locals* locals) {
    if (locals->size == 0) {
        // no frame_ to leave
        locals->frame = 0;
    }
    else {
        // remove all vars in current frame
        locals->size = locals->frame;
        locals->frame = locals->stack[locals->size - 1].value.frame;
        locals->size--;
    }
}

VarName* locals_find_name(VarName** head, const char* name, int len) {
    if (len <= 0) {
        return NULL;
    }

    VarName* var;
    DL_FOREACH(*head, var) {
        if ((int)strlen(var->name) == len &&
                case_compare_n(name, var->name, len) == 0) {
            return var;
        }
    }

    return NULL;
}

void f_locals_add_name(Locals* locals, const char* name, int len,
                       VarType type, int index) {
    if (len <= 0) {
        return;
    }

    VarName* found = locals_find_name(&locals->names, name, len);
    if (found != NULL) {
        error(ErrorDuplicateDefinition, "%.*s", len, name);
        return;
    }

    VarName* var = varname_add(&locals->names, name, len, type, index);
    switch (var->type) {
    case VT_INT:
        comma(xtXW_TO_LOCAL);
        break;
    case VT_DINT:
        comma(xtXD_TO_LOCAL);
        break;
    case VT_FLOAT:
        comma(xtXF_TO_LOCAL);
        break;
    default:
        assert(0);
    }
}

static bool check_in_colon() {
    if (CS_DEPTH() != 1 ||
            CS_PEEK(0).type != POS_COLON_START) {
        error(ErrorCompilerNesting, "");
        return false;
    }
    return true;
}

void f_locals_parse(Locals* locals) {
    if (!check_in_colon()) {
        return;
    }

    int state = 0;  // collecting locals to be initialized from stack
    VarType type = VT_INT;
    VarName* init_locals = NULL;
    VarName* uninit_locals = NULL;

    // collect local variable names
    while (true) {
        int len;
        const char* name = parse_word(BL, &len);
        if (len == 0) {
            break;  // end of locals
        }

        // convert to uppercase for case-insensitive comparison
        char* name_str = add_stringz(name, len);
        str_toupper(name_str);

        if (strcmp(name_str, ":}") == 0) {             // ANS
            break;    // end of locals
        }
        else if (strcmp(name_str, "}") == 0) {         // Gforth
            break;    // end of locals
        }
        else if (strcmp(name_str, "|") == 0) {         // ANS
            state = 1;    // collecting uninitialized locals
        }
        else if (strcmp(name_str, "--") == 0) {
            state = 2;    // collecting and discarding output params
        }
        else if (strcmp(name_str, "W:") == 0) {
            type = VT_INT;
        }
        else if (strcmp(name_str, "D:") == 0) {
            type = VT_DINT;
        }
        else if (strcmp(name_str, "F:") == 0) {
            type = VT_FLOAT;
        }
        else if (state == 0) {
            // initialized locals
            varname_add(&init_locals, name, len, type, 0);
            type = VT_INT;
        }
        else if (state == 1) {
            // uninitialized locals
            varname_add(&uninit_locals, name, len, type, 0);
            type = VT_INT;
        }
        else if (state == 2) {
            // discard output params
        }
    }

    // build output code
    while (init_locals != NULL) {
        VarName* var = init_locals->prev;   // get last element
        f_locals_add_name(locals, var->name, (int)strlen(var->name), var->type,
                          locals->index++);
        DL_DELETE(init_locals, var);
        varname_free(var);
    }

    while (uninit_locals != NULL) {
        VarName* var = uninit_locals->prev;   // get last element
        switch (var->type) {
        case VT_INT:
            comma(xtXLITERAL);
            comma(0);
            break;
        case VT_DINT:
            comma(xtX2LITERAL);
            dcomma(0);
            break;
        case VT_FLOAT:
            comma(xtXFLOAT);
            f_comma(0.0);
            break;
        default:
            assert(0);
        }
        f_locals_add_name(locals, var->name, (int)strlen(var->name), var->type,
                          locals->index++);
        DL_DELETE(uninit_locals, var);
        varname_free(var);
    }
}

void f_locals_get(Locals* locals, int index) {
    int i = index + locals->frame;
    if (i < 0 || i >= locals->size) {
        error(ErrorLocalsStackUnderflow, "");
    }

    switch (locals->stack[i].type) {
    case VT_INT:
        PUSH(locals->stack[i].value.n);
        break;
    case VT_DINT:
        DPUSH(locals->stack[i].value.d);
        break;
    case VT_FLOAT:
        F_PUSH(locals->stack[i].value.f);
        break;
    default:
        assert(0);
    }
}

void f_locals_set(Locals* locals, int index) {
    int i = index + locals->frame;
    if (i < 0 || i >= locals->size) {
        error(ErrorLocalsStackUnderflow, "");
    }

    switch (locals->stack[i].type) {
    case VT_INT:
        locals->stack[i].value.n = POP();
        break;
    case VT_DINT:
        locals->stack[i].value.d = DPOP();
        break;
    case VT_FLOAT:
        locals->stack[i].value.f = F_POP();
        break;
    default:
        assert(0);
    }
}
