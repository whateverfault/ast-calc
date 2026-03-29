#include <string.h>
#include <assert.h>
#include <math.h>

#include "parser/parser.h"

#define NOTHING_IMPLEMENTATION
#include "nothing/nothing.h"

#include "executor.h"
#include "funcs.h"

static Var builtin_vars[] = {
    (Var){
        .name = "pi",
        .val = M_PI,
        .constant = true,
    },
    (Var){
        .name = "e",
        .val = M_E,
        .constant = true,
    },
    (Var){
        .name = "nan",
        .val = NAN,
        .constant = true,
    },
};

#define builtin_vars_count sizeof(builtin_vars)/sizeof(builtin_vars[0])

static Func builtin_funcs[] = {
    (Func){
        .name = "sin",
        .func = sin_func,
        .args_count = 1,
        .constant = true,
    },
    (Func){
        .name = "cos",
        .func = cos_func,
        .args_count = 1,
        .constant = true,
    },
    (Func){
        .name = "tg",
        .func = tg_func,
        .args_count = 1,
        .constant = true,
    },
    (Func){
        .name = "ctg",
        .func = ctg_func,
        .args_count = 1,
        .constant = true,
    },
    (Func){
        .name = "log",
        .func = log_func,
        .args_count = 2,
        .constant = true,
    },
};

#define builtin_funcs_count sizeof(builtin_funcs)/sizeof(builtin_funcs[0])

Var *alloc_var(char *name, double val, bool constant) {
    Var *var = (Var*)malloc(sizeof(Var));
    assert(var != NULL && "Memory allocation failed");

    var->name = name;
    var->val = val;
    var->constant = constant;
    
    return var;
}

bool get_var(Executor *e, const char *name, size_t name_len, Var **variable) {
    for (size_t i = 0; i < builtin_vars_count; ++i) {
        if (strncmp(name, builtin_vars[i].name, name_len) == 0) {
            *variable = &builtin_vars[i];
            return true;
        }
    }

    *variable = hm_get(e->vars, name);
    return *variable != NULL;
}

bool get_func(Executor *e, const char *name, size_t name_len, Func **func) {
    for (size_t i = 0; i < builtin_funcs_count; ++i) {
        if (strncmp(name, builtin_funcs[i].name, name_len) == 0) {
            *func = &builtin_funcs[i];
            return true;
        }
    }

    *func = hm_get(e->funcs, name);
    return *func != NULL;
}

bool resolve_name(Executor *e, AST_Node *node, Var **var) {
    AST_NodeName *name_node = (void*)node;
    return get_var(e, name_node->name, strlen(name_node->name), var) && var != NULL;
}

bool resolve_func(Executor *e, AST_Node *node, Func **func) {
    AST_NodeCall *call_node = (void*)node;
    return get_func(e, call_node->name, strlen(call_node->name), func) && func != NULL;
}

bool is_node_value(AST_Node *node) {
    return node->kind == AST_NUM || node->kind == AST_NAME || node->kind == AST_CALL;
}

bool is_assignment(AST_Node *node) {
    bool result = node->kind == AST_BINOP;
    AST_NodeBinOp *op = (void*)node;

    result &= op->op == BINOP_EQ;
    return result;
}

ErrorKind get_node_value(Executor *e, AST_Node *node, double *val) {
    if (!is_node_value(node)) {
        return ERROR_NOT_DEFINED;
    }

    switch (node->kind) {
        case AST_NUM: {
            *val = ((AST_NodeNum*)node)->val;
        } break;

        case AST_NAME: {
            Var *var = NULL;
            if (!resolve_name(e, node, &var) || var == NULL) {
                return ERROR_NOT_DEFINED;
            }

            *val = var->val;
        } break;

        case AST_CALL: {
            Func *func = NULL;
            if (!resolve_func(e, node, &func) || func == NULL) {
                return ERROR_NOT_DEFINED;
            }

            AST_NodeCall *call = ((AST_NodeCall*)node);
            ErrorKind err = exec_func(e, func, call->args, val);
            if (err != ERROR_NONE) {
                return err;
            }
        } break;
            
        default: break;
    }

    return ERROR_NONE;
}

AST_Node *execute_binop(Executor *e, AST_Node *root) {
    assert(root->kind == AST_BINOP);

    AST_NodeBinOp *binop = (void*)root;

    AST_Node *lhs = binop->lhs;
    if (!is_assignment(root)) {
        lhs = execute(e, binop->lhs);
    }
    AST_Node *rhs = execute(e, binop->rhs);

    if (lhs->kind == AST_ERROR) {
        return lhs;
    }

    if (rhs->kind == AST_ERROR) {
        return rhs;
    }

    double lhs_num;
    double rhs_num;
    double res = 0;

    ErrorKind err = get_node_value(e, lhs, &lhs_num);
    if (!is_assignment(root) && err != ERROR_NONE) {
        return (void*)alloc_error(err);
    }

    err = get_node_value(e, rhs, &rhs_num);
    if (err != ERROR_NONE) {
        return (void*)alloc_error(err);
    }
    
    switch (binop->op) {
        case BINOP_PLUS: {
            res = lhs_num + rhs_num;
        } break;

        case BINOP_MINUS: {
            res = lhs_num - rhs_num;
        } break;

        case BINOP_MULT: {
            res = lhs_num * rhs_num;
        } break;

        case BINOP_DIV: {
            if (rhs_num == 0.0) {
                return (void*)alloc_error(ERROR_DIV_BY_ZERO);
            }
            
            res = lhs_num / rhs_num;
        } break;

        case BINOP_MOD: {
            if (rhs_num == 0.0) {
                return (void*)alloc_error(ERROR_DIV_BY_ZERO);
            }
            
            res = fmod(lhs_num, rhs_num);
        } break;

        case BINOP_POW: {
            if (rhs_num == 0.0) {
                return (void*)alloc_error(ERROR_DIV_BY_ZERO);
            }
            
            res = pow(lhs_num, rhs_num);
        } break;

        case BINOP_EQ: {
            if (lhs->kind != AST_NAME) {
                return (void*)alloc_error(ERROR_CANNOT_ASSIGN_TO_CONST);
            }

            double val = 0;
            err = get_node_value(e, rhs, &val);
            if (err != ERROR_NONE) {
                return (void*)alloc_error(err);
            }
            
            char *name = ((AST_NodeName*)lhs)->name;
            Var *var = alloc_var(name, val, false);
            hm_put(e->vars, name, (void*)var);

            res = val;
        } break;
            
        default: break;
    }
    
    return (void*)alloc_num(res);
}

AST_Node *execute_unop(Executor *e, AST_Node *root) {
    assert(root->kind == AST_UNOP);

    AST_NodeUnOp *unop = (void*)root;
    AST_Node *expr = execute(e, unop->expr);

    if (expr->kind == AST_ERROR) {
        return expr;
    }

    double value;
    ErrorKind err = get_node_value(e, expr, &value);
    if (err != ERROR_NONE) {
        return (void*)alloc_error(err);
    }
    
    switch (unop->op) {
        case UNOP_PLUS: return (void*)alloc_num(value);
        case UNOP_MINUS: return (void*)alloc_num(-value);
        default: break;
    }

    assert(0 && "UNREACHABLE");
}

AST_Node *unwrap_name(Executor *e, AST_Node *root) {
    double val;
    ErrorKind err = get_node_value(e, root, &val);
    if (err != ERROR_NONE) {
        return (void*)alloc_error(err);
    }
            
    return (void*)alloc_num(val);
}

AST_Node *execute_call(Executor *e, AST_Node *node) {
    assert(node->kind == AST_CALL);

    AST_NodeCall *call = (AST_NodeCall*)node;
    Func *func;
    if (!resolve_func(e, node, &func)) {
        return (void*)alloc_error(ERROR_NOT_DEFINED);
    }

    double result = 0;
    ErrorKind err = exec_func(e, func, call->args, &result);
    if (err != ERROR_NONE) {
        return (void*)alloc_error(err);
    }

    return (void*)alloc_num(result);
}

AST_Node *execute(Executor *e, AST_Node *root) {
    AST_Node *node = NULL;

    switch (root->kind) {
        case AST_BINOP: {
            node = execute_binop(e, root);
        } break;

        case AST_UNOP: {
            node = execute_unop(e, root);
        } break;

        case AST_CALL: {
            node = execute_call(e, root);
        } break;
            
        case AST_NAME: {
            node = unwrap_name(e, root);
        } break;
            
        case AST_NUM:
        case AST_ERROR: {
            node = root;
        } break;

        default: break;
    }

    return node;
} 

void executor_init(Executor *e) {
    e->vars = hm_alloc();
    e->funcs = hm_alloc();
}