#ifndef FUNCS_H
#define FUNCS_H

#include  "executor.h"
#include "parser/parser.h"

ErrorKind exec_func(Scope *scope, Func *func, Args args, double *result);

ErrorKind sin_func(double *args, double *result);
ErrorKind cos_func(double *args, double *result);
ErrorKind tg_func(double *args, double *result);
ErrorKind ctg_func(double *args, double *result);
ErrorKind log_func(double *args, double *result);

#endif //FUNCS_H
