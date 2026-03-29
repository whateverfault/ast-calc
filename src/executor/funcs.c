#include <math.h>

#include "funcs.h"
#include "nothing/nothing.h"

ErrorKind check_args_count(Func *func, Args args) {
    if (args.count < func->args_count) {
        return ERROR_TOO_FEW_ARGS;
    }
    
    if (args.count > func->args_count) {
        return ERROR_TOO_MANY_ARGS;
    }

    return ERROR_NONE;
}

ErrorKind unwrap_args(Executor *e, Args args, double **unwrapped) {
    double *func_args = (double*)malloc(sizeof(double) * args.count);
    for (size_t i = 0; i < args.count; ++i) {
        AST_Node *result = execute(e, args.items[i]);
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

ErrorKind exec_func(Executor *e, Func *func, Args args, double *result) {
    ErrorKind err = check_args_count(func, args);
    if (err != ERROR_NONE) {
        return err;
    }

    double *unwrapped = NULL;
    err = unwrap_args(e, args, &unwrapped);
    if (err != ERROR_NONE || unwrapped == NULL) {
        return err;
    }
    
    assert((void*)func->func != (void*)exec_func);
    err = func->func(unwrapped, result);
    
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