#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "executor/executor.h"
#include "parser/parser.h"
#include "lexer/lexer.h"

void print_error(AST_NodeError *err) {
    if (err->kind == ERROR_NONE) {
        return;
    }
    
    printf("ERROR: ");

    switch (err->err) {
        case ERROR_WRONG_NUMBER_FORMAT: {
            printf("Wrong number format.\n");
        } break;

        case ERROR_VALUE_OUT_OF_RANGE: {
            printf("Value out of range.\n");
        } break;

        case ERROR_DIV_BY_ZERO: {
            printf("Division by zero.\n");
        } break;

        case ERROR_UNMATCHED_PAREN: {
            printf("Unmatched parenthesis.\n");
        } break;

        case ERROR_UNEXPECTED_TOKEN: {
            printf("Unexpected token.\n");
        } break;

        case ERROR_NOT_DEFINED: {
            printf("Identifier is not defined.\n");
        } break;

        case ERROR_CANNOT_ASSIGN_TO_CONST: {
            printf("Cannot assign to constant.\n");
        } break;

        case ERROR_TOO_FEW_ARGS: {
            printf("Too few arguments.\n");
        } break;

        case ERROR_TOO_MANY_ARGS: {
            printf("Too many arguments.\n");
        } break;

        default: break;
    }
}

void sanitize_expr(char *expr, size_t expr_len) {
    for (size_t i = 0; i < expr_len; ++i) {
        if (expr[i] == '\n' || expr[i] == '\r') {
            expr[i] = '\0';
        }
    }
}

int main(void) {
    char expr[1024+1];
    
    Executor e = {0};
    executor_init(&e);
    
    while (true) {
        memset(expr, 0, 1024);
        printf("> ");
        fgets(expr, 1024, stdin);
    
        Lexer l = {
            .source = expr,
            .source_len = strlen(expr),
            .pos = 0,
        };

        sanitize_expr(l.source, l.source_len);
        
        lexer_init(&l);
    
        AST_Node *parsed = parse_expr(&l, 0);
        AST_Node *result = execute(&e, parsed);

        switch (result->kind) {
            case AST_NUM: {
                AST_NodeNum *num = (void*)result;
                printf("%f\n", num->val);
            } break;

            case AST_ERROR: {
                AST_NodeError *err = (void*)result;
                print_error(err);
            } break;
            
            default: break;
        }

        ast_free(parsed);
    }
}
