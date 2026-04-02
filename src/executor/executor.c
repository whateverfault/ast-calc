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

static FuncBuiltIn builtin_funcs[] = {
    (FuncBuiltIn){
        .name = "sin",
        .func = sin_func,
        .args_count = 1,
    },
    (FuncBuiltIn){
        .name = "cos",
        .func = cos_func,
        .args_count = 1,
    },
    (FuncBuiltIn){
        .name = "tg",
        .func = tg_func,
        .args_count = 1,
    },
    (FuncBuiltIn){
        .name = "ctg",
        .func = ctg_func,
        .args_count = 1,
    },
    (FuncBuiltIn){
        .name = "log",
        .func = log_func,
        .args_count = 2,
    },
};

#define builtin_funcs_count sizeof(builtin_funcs)/sizeof(builtin_funcs[0])

Var *alloc_var(char *name, double val, bool constant) {
    Var *var = (Var*)malloc(sizeof(Var));
    assert(var != NULL && "Memory allocation failed");

    var->name = strdup(name);
    var->val = val;
    var->constant = constant;
    
    return var;
}

FuncCustom *alloc_func(char *name, Patterns args, AST_Node *body, bool constant) {
    FuncCustom *func = (FuncCustom*)malloc(sizeof(FuncCustom));
    assert(func != NULL && "Memory allocation failed");

    func->kind = FUNC_CUSTOM;
    func->name = strdup(name);
    func->body = body;
    func->args = args;
    func->constant = constant;

    return func;
}

bool get_var(Scope *scope, const char *name, size_t name_len, Var **variable) {
    for (size_t i = 0; i < builtin_vars_count; ++i) {
        if (strncmp(name, builtin_vars[i].name, name_len) == 0) {
            *variable = &builtin_vars[i];
            return true;
        }
    }

    *variable = hm_get(scope->vars, name);
    return *variable != NULL;
}

bool get_func(Scope *scope, const char *name, size_t name_len, Func **func) {
    for (size_t i = 0; i < builtin_funcs_count; ++i) {
        if (strncmp(name, builtin_funcs[i].name, name_len) == 0) {
            *func = (void*)&builtin_funcs[i];
            return true;
        }
    }

    *func = hm_get(scope->funcs, name);
    return *func != NULL;
}

bool resolve_name(Scope *scope, AST_Node *node, Var **var) {
    AST_NodeName *name_node = (void*)node;
    return get_var(scope, name_node->name, strlen(name_node->name), var) && var != NULL;
}

bool resolve_func(Scope *scope, AST_Node *node, Func **func) {
    AST_NodeCall *call_node = (void*)node;
    return get_func(scope, call_node->name, strlen(call_node->name), func) && func != NULL;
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

ErrorKind get_node_value(Scope *scope, AST_Node *node, double *val) {
    if (node->kind == AST_ERROR) {
        return ((AST_NodeError*)node)->err;
    }

    if (!is_node_value(node)) {
        return ERROR_NOT_DEFINED;
    }

    switch (node->kind) {
        case AST_NUM: {
            *val = ((AST_NodeNum*)node)->val;
        } break;

        case AST_NAME: {
            Var *var = NULL;
            if (!resolve_name(scope, node, &var) || var == NULL) {
                return ERROR_NOT_DEFINED;
            }

            *val = var->val;
        } break;

        case AST_CALL: {
            Func *func = NULL;
            if (!resolve_func(scope, node, &func) || func == NULL) {
                return ERROR_NOT_DEFINED;
            }

            AST_NodeCall *call = ((AST_NodeCall*)node);
            ErrorKind err = exec_func(scope, func, call->args, val);
            if (err != ERROR_NONE) {
                return err;
            }
        } break;
            
        default: break;
    }

    return ERROR_NONE;
}

AST_Node *execute_binop(Scope *scope, AST_Node *root) {
    assert(root->kind == AST_BINOP);

    AST_NodeBinOp *binop = (void*)root;

    AST_Node *lhs = binop->lhs;
    if (!is_assignment(root)) {
        lhs = execute_expr(scope, binop->lhs);
    }
    AST_Node *rhs = execute_expr(scope, binop->rhs);

    if (lhs->kind == AST_ERROR) {
        return lhs;
    }

    if (rhs->kind == AST_ERROR) {
        return rhs;
    }

    double lhs_num;
    double rhs_num;
    double res = 0;

    ErrorKind err = get_node_value(scope, lhs, &lhs_num);
    if (!is_assignment(root) && err != ERROR_NONE) {
        return (void*)alloc_error(err);
    }

    err = get_node_value(scope, rhs, &rhs_num);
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
            err = get_node_value(scope, rhs, &val);
            if (err != ERROR_NONE) {
                return (void*)alloc_error(err);
            }
            
            char *name = ((AST_NodeName*)lhs)->name;
            Var *var = alloc_var(name, val, false);
            hm_put(scope->vars, name, (void*)var);

            res = val;
        } break;
            
        default: break;
    }
    
    return (void*)alloc_num(res);
}

AST_Node *execute_unop(Scope *scope, AST_Node *root) {
    assert(root->kind == AST_UNOP);

    AST_NodeUnOp *unop = (void*)root;
    AST_Node *expr = execute_expr(scope, unop->expr);

    if (expr->kind == AST_ERROR) {
        return expr;
    }

    double value;
    ErrorKind err = get_node_value(scope, expr, &value);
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

AST_Node *execute_call(Scope *scope, AST_Node *node) {
    assert(node->kind == AST_CALL);

    AST_NodeCall *call = (AST_NodeCall*)node;
    Func *func;
    if (!resolve_func(scope, node, &func)) {
        return (void*)alloc_error(ERROR_NOT_DEFINED);
    }

    double result = 0;
    ErrorKind err = exec_func(scope, func, call->args, &result);
    if (err != ERROR_NONE) {
        return (void*)alloc_error(err);
    }

    return (void*)alloc_num(result);
}

AST_Node *unwrap_name(Scope *scope, AST_Node *root) {
    double val;
    ErrorKind err = get_node_value(scope, root, &val);
    if (err != ERROR_NONE) {
        return (void*)alloc_error(err);
    }
            
    return (void*)alloc_num(val);
}

AST_Node *execute_expr(Scope *scope, AST_Node *root) {
    AST_Node *node = NULL;

    switch (root->kind) {
        case AST_BINOP: {
            node = execute_binop(scope, root);
        } break;

        case AST_UNOP: {
            node = execute_unop(scope, root);
        } break;

        case AST_CALL: {
            node = execute_call(scope, root);
        } break;
            
        case AST_NAME: {
            node = unwrap_name(scope, root);
        } break;
            
        case AST_NUM: {
            AST_NodeNum *num_node = (AST_NodeNum*)root;
            node = (void*)alloc_num(num_node->val);
        } break;
            
        case AST_ERROR: {
            AST_NodeError *num_node = (AST_NodeError*)root;
            node = (void*)alloc_error(num_node->err);
        } break;

        default: break;
    }

    return node;
}

void register_def(Scope *scope, AST_Node *root) {
    assert(root->kind == AST_DEF);

    AST_NodeDef *def = (AST_NodeDef*)root;
    FuncCustom *func = alloc_func(def->name, def->args, def->body, false);

    assert(hm_put(scope->funcs, def->name, func) == 0 && "Failed to register function.");
}

Output execute(Scope *scope, AST_Node *root) {
    Output output = {
        .result = 0,
        .err = ERROR_NONE,
        .has_output = false,
    };

    switch (root->kind) {
        case AST_DEF: {
            register_def(scope, root);
        } break;

        default: {
            AST_Node *node = execute_expr(scope, root);
            
            output.err = get_node_value(scope, node, &output.result);
            output.has_output = true;
            
            ast_free(node);
        }
    }

    ast_free(root);
    return output;
}

void scope_init(Scope *scope) {
    scope->vars = hm_alloc();
    scope->funcs = hm_alloc();
}