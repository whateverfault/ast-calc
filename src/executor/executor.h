#ifndef EXECUTOR_H
#define EXECUTOR_H

#include <stdbool.h>

#include "parser/parser.h"

typedef struct {
    char *name;
    double val;
    bool constant;
} Var;

typedef struct Func Func;
#define FUNC_FIELDS FuncKind kind;

typedef ErrorKind (*func_t)(double *args, double *result);

typedef enum {
    FUNC_BUILT_IN,
    FUNC_CUSTOM,
} FuncKind;

typedef struct Func {
    FUNC_FIELDS
} Func;

typedef struct {
    FUNC_FIELDS
    char *name;
    size_t args_count;
    func_t func;
} FuncBuiltIn;

typedef struct {
    FUNC_FIELDS
    char *name;
    Patterns args;
    AST_Node *body;
    bool constant;
} FuncCustom;

typedef struct HashMap HashMap;
typedef struct {
    HashMap *vars;
    HashMap *funcs;
} Scope;

typedef struct {
    double result;
    ErrorKind err;
    bool has_output;
} Output;

void scope_init(Scope *scope);

ErrorKind get_node_value(Scope *scope, AST_Node *node, double *val);

AST_Node *execute_expr(Scope *scope, AST_Node *root);
Output execute(Scope *scope, AST_Node *root);

#endif //EXECUTOR_H
