#include <math.h>

#include "funcs.h"
#include "nothing/nothing.h"

ErrorKind check_args_count(Func *func, Args args) {
    switch (func->kind) {
        case FUNC_BUILT_IN: {
            FuncBuiltIn *built_in = (void*)func;
            
            if (args.count < built_in->args_count) {
                return ERROR_TOO_FEW_ARGS;
            }
    
            if (args.count > built_in->args_count) {
                return ERROR_TOO_MANY_ARGS;
            }
        } break;

        case FUNC_CUSTOM: {
            FuncCustom *custom = (void*)func;
            
            if (args.count < custom->args.count) {
                return ERROR_TOO_FEW_ARGS;
            }
    
            if (args.count > custom->args.count) {
                return ERROR_TOO_MANY_ARGS;
            }
        } break;
    }

    return ERROR_NONE;
}

ErrorKind unwrap_args(Scope *e, Args args, double **unwrapped) {
    double *func_args = (double*)malloc(sizeof(double) * args.count);
    for (size_t i = 0; i < args.count; ++i) {
        AST_Node *result = execute_expr(e, args.items[i]);
        if (result->kind == AST_ERROR) {
            free(func_args);
            return ((AST_NodeError*)result)->err;
        }

        ErrorKind err = get_node_value(e, result, &func_args[i]);
        if (err != ERROR_NONE) {
            free(func_args);
            return err;
        }
    }

    *unwrapped = func_args;
    return ERROR_NONE;
}

static size_t recursion_depth = 0;
static const size_t max_recursion_depth = 1024;

ErrorKind exec_func(Scope *scope, Func *func, Args args, double *result) {
    if (recursion_depth > max_recursion_depth) {
        return ERROR_RECURSION_LIMIT_EXCEEDED;
    }
    
    ErrorKind err = check_args_count((void*)func, args);
    if (err != ERROR_NONE) {
        return err;
    }

    double *unwrapped = NULL;
    err = unwrap_args(scope, args, &unwrapped);
    if (err != ERROR_NONE || unwrapped == NULL) {
        return err;
    }

    ++recursion_depth;
    
    switch (func->kind) {
        case FUNC_BUILT_IN: {
            FuncBuiltIn *built_in = (void*)func;
            err = built_in->func(unwrapped, result);
        } break;

        case FUNC_CUSTOM: {
            FuncCustom *custom = (void*)func;
            
            HashMap *local_vars = hm_alloc();
            for (size_t i = 0; i < args.count; ++i) {
                assert(hm_put(local_vars, custom->args.items[i]->name, &unwrapped[i]) == 0);
            }
            
            Scope local_scope = {
                .vars = local_vars,
                .funcs = scope->funcs,
            };

            Output output = execute(&local_scope, custom->body);
            if (output.has_output) {
                *result = output.result;
            }

            err = output.err;
            
            hm_free(local_vars);
        } break;
    }

    --recursion_depth;
    
    free(unwrapped);
    return err;
}

ErrorKind sin_func(double *args, double *result) {
    *result = sin(args[0]);
    return ERROR_NONE;
}

ErrorKind cos_func(double *args, double *result) {
    *result = cos(args[0]);
    return ERROR_NONE;
}

ErrorKind tg_func(double *args, double *result) {
    *result = tan(args[0]);
    return ERROR_NONE;
}

ErrorKind ctg_func(double *args, double *result) {
    *result = tan(M_PI/2 - args[0]);
    return ERROR_NONE;
}

ErrorKind log_func(double *args, double *result) {
    *result = log(args[1]) / log(args[0]);
    return ERROR_NONE;
}