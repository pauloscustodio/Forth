//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#pragma once

#include "types.h"

typedef enum { VT_FRAME, VT_INT, VT_DINT, VT_FLOAT } VarType;

typedef struct VarName {
    VarType type;                   // type of variable
    char* name;                     // local name
    int index;                      // index in the stack frame
    struct VarName* next;           // next variable in the linked list
    struct VarName* prev;           // previous variable in the linked list
} VarName;

VarName* varname_add(VarName** head, const char* name, int len, VarType type,
                     int index);
void varname_free(VarName* var);
void varname_free_all(VarName** head);

typedef struct VarValue {
    VarType type;
    union {
        int frame;
        int n;
        dint d;
        double f;
    } value;
} VarValue;

typedef struct Locals {
    VarValue* stack;                // stack of local variable values
    int size;                       // current size of the stack
    int capacity;                   // capacity of the stack
    int frame;                      // index of current stack frame
    int index;                      // index of the next variable to be added
    VarName* names;                 // head of the linked list of variable names
} Locals;

VarValue* varvalue_add(Locals* locals, VarType type);

void locals_init(Locals* locals);
void locals_cleanup(Locals* locals);
void locals_clear(Locals* locals);
void locals_enter_frame(Locals* locals);
void locals_leave_frame(Locals* locals);
VarName* locals_find_name(VarName** head, const char* name, int len);

void f_locals_add_name(Locals* locals, const char* name, int len, VarType type,
                       int index);
void f_locals_parse(Locals* locals);
void f_locals_get(Locals* locals, int index);
void f_locals_set(Locals* locals, int index);
