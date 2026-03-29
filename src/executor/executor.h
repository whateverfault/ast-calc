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
typedef ErrorKind (*func_t)(double *args, double *result);

typedef struct Func {
    char *name;
    size_t args_count;
    func_t func;
    bool constant;
} Func;

typedef struct HashMap HashMap;
typedef struct {
    HashMap *vars;
    HashMap *funcs;
} Executor;

ErrorKind get_node_value(Executor *e, AST_Node *node, double *val);

AST_Node *execute(Executor *e, AST_Node *root);
void executor_init(Executor *e);

#endif //EXECUTOR_H
