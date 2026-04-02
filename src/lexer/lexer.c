#include "ctype.h"
#include "lexer.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define CURRENT(l) (l)->source[(l)->pos]
#define INBOUNDS(l) ((l)->pos < (l)->source_len && CURRENT(l) != '\0')

void skip_whitespaces(Lexer *l) {
    while (INBOUNDS(l) && CURRENT(l) == ' ') {
        ++l->pos;
    }
}

bool is_op(char cur) {
    return cur == '+' || cur == '-' ||
           cur == '*' || cur == '/' ||
           cur == '%' || cur == '^' ||
           cur == '=';
}

Token lexer_get_number(Lexer *l) {
    size_t start = l->pos;
    
    while (INBOUNDS(l) && (isdigit(CURRENT(l)) || CURRENT(l) == '.')) {
        ++l->pos;
    }
        
    size_t num_len = l->pos - start;
    char *num = (char*)malloc(sizeof(char) * (num_len + 1));

    for (size_t i = 0; i < num_len; ++i) {
        if (l->source[start + i] == ',') {
            num[i] = '.';
            continue;
        }
            
        num[i] = l->source[start + i];
    }

    num[num_len] = '\0';

    return (Token){
        .val = num,
        .kind = TOKEN_NUM,
    };
}

Token lexer_get_name(Lexer *l) {
    size_t start = l->pos;
    
    while (INBOUNDS(l) && CURRENT(l) != ' ' && CURRENT(l) != '(' && CURRENT(l) != ')' && CURRENT(l) != '.' && CURRENT(l) != ',' && !is_op(CURRENT(l))) {
        ++l->pos;
    }
        
    size_t name_len = l->pos - start;
    char *name = (char*)malloc(sizeof(char) * (name_len + 1));

    for (size_t i = 0; i < name_len; ++i) {
        name[i] = l->source[start + i];
    }

    name[name_len] = '\0';

    return (Token){
        .val = name,
        .kind = TOKEN_NAME,
    };
}

Token lexer_next(Lexer *l) {
    skip_whitespaces(l);
    
    if (!INBOUNDS(l)) {
        return (Token){
            .val = "",
            .kind = TOKEN_EOF,
        };
    }
    
    Token tok = {
        .kind = TOKEN_NONE,
    };
    
    switch (CURRENT(l)) {
        case '+': {
            tok = (Token){
                .val = "+",
                .kind = TOKEN_OP,
            };
        } break;

        case '-': {
            tok = (Token){
                .val = "-",
                .kind = TOKEN_OP,
            };
        } break;

        case '*': {
            tok = (Token){
                .val = "*",
                .kind = TOKEN_OP,
            };
        } break;

        case '/': {
            tok = (Token){
                .val = "/",
                .kind = TOKEN_OP,
            };
        } break;

        case '%': {
            tok = (Token){
                .val = "%",
                .kind = TOKEN_OP,
            };
        } break;

        case '^': {
            tok = (Token){
                .val = "^",
                .kind = TOKEN_OP,
            };
        } break;

        case '=': {
            tok = (Token){
                .val = "=",
                .kind = TOKEN_OP,
            };
        } break;

        case '(': {
            tok = (Token){
                .val = "(",
                .kind = TOKEN_LPAREN,
            };
        } break;

        case ')': {
            tok = (Token){
                .val = ")",
                .kind = TOKEN_RPAREN,
            };
        } break;

        case ',': {
            tok = (Token){
                .val = ",",
                .kind = TOKEN_COMMA,
            };
        } break;
            
        default: break;
    }

    if (tok.kind == TOKEN_NONE) {
        if (isdigit(CURRENT(l)) || CURRENT(l) == '.'){
            tok = lexer_get_number(l);
        }
        else {
            tok = lexer_get_name(l);

            if (strncmp(tok.val, "def", strlen(tok.val)) == 0) {
                tok.kind = TOKEN_KW_DEF;
            }
        }

        --l->pos;
    }
    
    ++l->pos;
    
    l->cur = tok;
    return tok;
}

void lexer_init(Lexer *l) {
    lexer_next(l);
}