#ifndef PARSER_H
#define PARSER_H

#include "lexer/lexer.h"

#define AST_FIELDS AST_Kind kind;

typedef enum {
    ERROR_NONE,
    
    ERROR_WRONG_NUMBER_FORMAT,
    ERROR_VALUE_OUT_OF_RANGE,
    ERROR_DIV_BY_ZERO,
    ERROR_UNMATCHED_PAREN,
    ERROR_UNEXPECTED_TOKEN,
    ERROR_NOT_DEFINED,
    ERROR_CANNOT_ASSIGN_TO_CONST,

    ERROR_TOO_FEW_ARGS,
    ERROR_TOO_MANY_ARGS,
    ERROR_RECURSION_LIMIT_EXCEEDED,
} ErrorKind;

typedef enum {
    AST_BINOP,
    AST_UNOP,
    AST_NUM,
    AST_NAME,
    AST_CALL,
    AST_DEF,
    AST_ERROR,
} AST_Kind;

typedef enum {
    BINOP_PLUS,
    BINOP_MINUS,
    BINOP_MULT,
    BINOP_DIV,
    BINOP_MOD,
    BINOP_POW,

    BINOP_EQ,
} BinaryOp;

typedef enum {
    UNOP_PLUS,
    UNOP_MINUS,
} UnaryOp;

typedef struct AST_Node AST_Node;
typedef struct AST_NodeName AST_NodeName;

typedef struct {
    AST_Node **items;
    size_t count;
    size_t capacity;
} Args;

typedef struct {
    AST_NodeName **items;
    size_t count;
    size_t capacity;
} Patterns;

typedef struct AST_Node {
    AST_FIELDS
} AST_Node;

typedef struct {
    AST_FIELDS
    BinaryOp op;
    AST_Node *lhs;
    AST_Node *rhs;
} AST_NodeBinOp;

typedef struct {
    AST_FIELDS
    BinaryOp op;
    AST_Node *expr;
} AST_NodeUnOp;

typedef struct {
    AST_FIELDS
    double val;
} AST_NodeNum;

typedef struct AST_NodeName {
    AST_FIELDS
    char *name;
} AST_NodeName;

typedef struct {
    AST_FIELDS
    char *name;
    Args args;
} AST_NodeCall;

typedef struct {
    AST_FIELDS
    char *name;
    Patterns args;
    AST_Node *body;
} AST_NodeDef;

typedef struct {
    AST_FIELDS
    ErrorKind err;
} AST_NodeError;

typedef struct {
    bool right_associative;
    size_t val;
} Precedence;

void ast_free(AST_Node *root);

AST_NodeBinOp *alloc_binop(AST_Node *lhs, BinaryOp op, AST_Node *rhs);
AST_NodeUnOp *alloc_unop(AST_Node *expr, UnaryOp op);
AST_NodeNum *alloc_num(double val);
AST_NodeName *alloc_name(char *name);
AST_NodeError *alloc_error(ErrorKind err);

AST_Node *parse_prefix_expr(Lexer *l);
AST_Node *parse_expr(Lexer *l, size_t min_prec);
AST_Node *parse(Lexer *l);

#endif //PARSER_H
