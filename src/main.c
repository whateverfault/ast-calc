#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "lexer/lexer.h"
#include "parser/parser.h"
#include "executor/executor.h"

void print_error(ErrorKind err) {
    if (err == ERROR_NONE) {
        return;
    }
    
    printf("ERROR: ");

    switch (err) {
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

        case ERROR_RECURSION_LIMIT_EXCEEDED: {
            printf("Recursion limit exceeded.\n");
        } break;

        default: break;
    }
}

void print_result(double result) {
    if (result == (long long)result) {
        printf("%lld\n", (long long)result);
    } else {
        printf("%.6f\n", result);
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
    
    Scope scope = {0};
    scope_init(&scope);
    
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
    
        AST_Node *parsed = parse(&l);
        Output output = execute(&scope, parsed);

        if (output.err != ERROR_NONE) {
            print_error(output.err);
        }
        else if (output.has_output) {
            print_result(output.result);
        }
    }
}
