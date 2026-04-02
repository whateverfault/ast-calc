#ifndef LEXER_H
#define LEXER_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    TOKEN_NONE,
    TOKEN_EOF,
    
    TOKEN_OP,
    TOKEN_NUM,
    TOKEN_NAME,
    TOKEN_KW_DEF,
    
    TOKEN_LPAREN,
    TOKEN_RPAREN,

    TOKEN_COMMA,
} TokenKind;

typedef struct {
    char *val;
    TokenKind kind;
} Token;

typedef struct {
    char *source;
    size_t source_len;
    size_t pos;
    Token cur;
} Lexer;

bool is_op(char cur);

Token lexer_next(Lexer *l);
void lexer_init(Lexer *l);

#endif //LEXER_H
