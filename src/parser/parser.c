#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>

#include "parser.h"
#include "nothing/nothing.h"

void ast_free(AST_Node *root) {
    switch (root->kind) {
        case AST_BINOP: {
            AST_NodeBinOp *binop = ((AST_NodeBinOp*)root);
            ast_free(binop->lhs);
            ast_free(binop->rhs);
            free(root);
        } break;

        case AST_UNOP: {
            AST_NodeUnOp *unop = ((AST_NodeUnOp*)root);
            ast_free(unop->expr);
            free(root);
        } break;

        case AST_NAME: {
            free(((AST_NodeName*)root)->name);
            free(root);
        } break;

        case AST_CALL: {
            AST_NodeCall *call = (AST_NodeCall*)root;
            free(call->name);
            da_free(call->args);
            free(root);
        } break;

        default: free(root);
    }
}

AST_NodeError *alloc_error(ErrorKind err) {
    AST_NodeError *tok = (AST_NodeError*)malloc(sizeof(AST_NodeError));
    assert(tok != NULL && "Memory allocation failed");

    tok->kind = AST_ERROR;
    tok->err = err;
    
    return tok;
}

AST_NodeNum *alloc_num(double val) {
    AST_NodeNum *tok = (AST_NodeNum*)malloc(sizeof(AST_NodeNum));
    assert(tok != NULL && "Memory allocation failed");
    
    tok->kind = AST_NUM;
    tok->val = val;
    
    return tok;
}

AST_NodeBinOp *alloc_binop(AST_Node *lhs, BinaryOp op, AST_Node *rhs) {
    AST_NodeBinOp *tok = (AST_NodeBinOp*)malloc(sizeof(AST_NodeBinOp));
    assert(tok != NULL && "Memory allocation failed");

    tok->kind = AST_BINOP;
    tok->lhs = lhs;
    tok->op = op;
    tok->rhs = rhs;
    
    return tok;
}

AST_NodeUnOp *alloc_unop(AST_Node *expr, UnaryOp op) {
    AST_NodeUnOp *tok = (AST_NodeUnOp*)malloc(sizeof(AST_NodeUnOp));
    assert(tok != NULL && "Memory allocation failed");

    tok->kind = AST_UNOP;
    tok->expr = expr;
    tok->op = op;
    
    return tok;
}

AST_NodeName *alloc_name(char *name) {
    AST_NodeName *tok = (AST_NodeName*)malloc(sizeof(AST_NodeName));
    assert(tok != NULL && "Memory allocation failed");

    tok->kind = AST_NAME;
    tok->name = name;
    
    return tok;
}

AST_NodeCall *alloc_call(char *name, Args args) {
    AST_NodeCall *tok = (AST_NodeCall*)malloc(sizeof(AST_NodeCall));
    assert(tok != NULL && "Memory allocation failed");

    tok->kind = AST_CALL;
    tok->name = name;
    tok->args = args;
    
    return tok;
}

AST_NodeDef *alloc_def(char *name, Patterns args, AST_Node *body) {
    AST_NodeDef *tok = (AST_NodeDef*)malloc(sizeof(AST_NodeDef));
    assert(tok != NULL && "Memory allocation failed");

    tok->kind = AST_DEF;
    tok->name = name;
    tok->args = args;
    tok->body = body;
    
    return tok;
}

bool is_binop(Token tok) {
    char op = tok.val[0];
    return tok.kind == TOKEN_OP && is_op(op);
}

BinaryOp get_binop(Token tok) {
    assert(is_binop(tok) && "Expected binary operation");

    char op = tok.val[0];
    switch (op) {
        case '+': return BINOP_PLUS;
        case '-': return BINOP_MINUS;
        case '*': return BINOP_MULT;
        case '/': return BINOP_DIV;
        case '%': return BINOP_MOD;
        case '^': return BINOP_POW;
        case '=': return BINOP_EQ;
            
        default: break;
    }

    assert(0 && "UNREACHABLE");
}

bool is_unop(Token tok) {
    char op = tok.val[0];
    return op == '+' || op == '-';
}

UnaryOp get_unop(Token tok) {
    assert(is_unop(tok) && "Expected unary operation");

    char op = tok.val[0];
    switch (op) {
        case '+': return UNOP_PLUS;
        case '-': return UNOP_MINUS;
            
        default: break;
    }

    assert(0 && "UNREACHABLE");
}

Precedence get_precedence(Token tok) {
    Precedence prec = {0};

    if (is_binop(tok)) {
        BinaryOp binop = get_binop(tok);
        
        switch (binop) {
            case BINOP_EQ: {
                prec.val = 0;
                prec.right_associative = true;
            } break;
            
            case BINOP_PLUS:
            case BINOP_MINUS:{
                prec.val = 1;
                prec.right_associative = false;
            } break;

            case BINOP_MULT:
            case BINOP_DIV:
            case BINOP_MOD: {
                prec.val = 2;
                prec.right_associative = false;
            } break;
            
            case BINOP_POW: {
                prec.val = 4;
                prec.right_associative = false;
            } break;

            default: break;
        }
    }
    else if (is_unop(tok)) {
        UnaryOp unop = get_unop(tok);
        
        switch (unop) {
            case UNOP_PLUS:
            case UNOP_MINUS:{
                prec.val = 3;
                prec.right_associative = false;
            } break;

            default: break;
        }
    }

    return prec;
}

AST_Node *parse_unop(Lexer *l) {
    assert(is_unop(l->cur) && "Expected unary operation");

    UnaryOp op = get_unop(l->cur);
    Precedence prec = get_precedence(l->cur);
    
    lexer_next(l);
    
    AST_Node *expr = parse_expr(l, prec.val + prec.right_associative);
    return (void*)alloc_unop(expr, op);
}

AST_Node *get_number(Lexer *l, double *number) {
    assert(l->cur.kind == TOKEN_NUM);
    errno = 0;
    
    char *end;
    double num = strtod(l->cur.val, &end);

    if (l->cur.val == end) {
        return (void*)alloc_error(ERROR_WRONG_NUMBER_FORMAT);
    }
    if (errno == ERANGE) {
        return (void*)alloc_error(ERROR_VALUE_OUT_OF_RANGE);
    }

    free(l->cur.val);
    
    lexer_next(l);
    *number = num;
    return NULL;
}

AST_Node *parse_number(Lexer *l) {
    double num = 0;
    AST_Node *err = get_number(l, &num);
    if (err != NULL) {
        return err;
    }
    
    return (void*)alloc_num(num);
}

AST_Node *parse_name(Lexer *l) {
    assert(l->cur.kind == TOKEN_NAME);
    char *name = l->cur.val;
    lexer_next(l);
    return (void*)alloc_name(name);
}

AST_Node *parse_prefix_expr(Lexer *l) {
    switch (l->cur.kind) {
        case TOKEN_OP: {
            return parse_unop(l);
        }

        case TOKEN_NUM: {
            return parse_number(l);
        }

        case TOKEN_NAME: {
            return parse_name(l);
        }
            
        case TOKEN_LPAREN: {
            lexer_next(l);
            AST_Node *node = parse_expr(l, 0);

            if (l->cur.kind != TOKEN_RPAREN) {
                return (void*)alloc_error(ERROR_UNMATCHED_PAREN);
            }

            lexer_next(l);
            return node;
        }
            
        default: break;
    }

    return (void*)alloc_error(ERROR_UNEXPECTED_TOKEN);
}

ErrorKind parse_args(Lexer *l, Args *args) {
    Args parsed = {0};
    while (l->cur.kind != TOKEN_RPAREN) {
        if (l->cur.kind == TOKEN_EOF) {
            da_free(parsed);
            return ERROR_UNMATCHED_PAREN;
        }

        AST_Node *expr = parse_expr(l, 0);
        da_append(&parsed, expr);

        if (l->cur.kind == TOKEN_COMMA) {
            lexer_next(l);
        }
    }

    lexer_next(l);

    *args = parsed;
    return ERROR_NONE;
}

AST_Node *parse_call_expr(Lexer *l, AST_Node *node) {
    assert(l->cur.kind == TOKEN_LPAREN);
    lexer_next(l);
            
    if (node->kind != AST_NAME) {
        ast_free(node);
        return (void*)alloc_error(ERROR_UNEXPECTED_TOKEN);
    }

    char *name = strdup(((AST_NodeName*)node)->name);

    Args args;
    ErrorKind err = parse_args(l, &args);
    if (err != ERROR_NONE) {
        free(name);
        return (void*)alloc_error(err);
    }
            
    node = (void*)alloc_call(name, args);
    return node;
}

AST_Node *parse_postfix_expr(Lexer *l, AST_Node *node) {
    switch (l->cur.kind) {
        case TOKEN_LPAREN: {
            node = parse_call_expr(l, node);
        } break;

        default: break;
    }

    return node;
}

AST_Node *parse_expr(Lexer *l, size_t min_prec) {
    AST_Node *lhs = parse_prefix_expr(l);
    lhs = parse_postfix_expr(l, lhs);

    while (is_binop(l->cur)) {
        Precedence prec = get_precedence(l->cur);
        if (prec.val < min_prec) break;

        Token binop_tok = l->cur;
        lexer_next(l);

        AST_Node *rhs = parse_expr(l, prec.val + prec.right_associative);
        lhs = (void*)alloc_binop(lhs, get_binop(binop_tok), rhs);
    }
    
    return lhs;
}

ErrorKind parse_patterns(Lexer *l, Patterns *args) {
    Patterns parsed = {0};
    while (l->cur.kind != TOKEN_RPAREN) {
        if (l->cur.kind == TOKEN_EOF) {
            da_free(parsed);
            return ERROR_UNMATCHED_PAREN;
        }

        AST_Node *expr = parse_expr(l, 0);
        if (expr->kind != AST_NAME) {
            da_free(parsed);
            return ERROR_UNEXPECTED_TOKEN;
        }
        
        da_append(&parsed, (void*)expr);

        if (l->cur.kind == TOKEN_COMMA) {
            lexer_next(l);
        }
    }

    lexer_next(l);

    *args = parsed;
    return ERROR_NONE;
}

AST_Node *parse_def(Lexer *l) {
    assert(l->cur.kind == TOKEN_KW_DEF);

    lexer_next(l);

    if (l->cur.kind != TOKEN_NAME) {
        free(l->cur.val);
        return (void*)alloc_error(ERROR_UNEXPECTED_TOKEN);
    }
    
    char *name = l->cur.val;

    lexer_next(l);

    if (l->cur.kind != TOKEN_LPAREN) {
        free(l->cur.val);
        return (void*)alloc_error(ERROR_UNEXPECTED_TOKEN);
    }

    lexer_next(l);
    
    Patterns args;
    ErrorKind err = parse_patterns(l, &args);
    if (err != ERROR_NONE) {
        free(name);
        return (void*)alloc_error(err);
    }

    if (!is_binop(l->cur) || get_binop(l->cur) != BINOP_EQ) {
        free(name);
        return (void*)alloc_error(ERROR_UNEXPECTED_TOKEN);
    }

    lexer_next(l);

    AST_Node *body = parse_expr(l, 0);
    if (body->kind == AST_ERROR){
        return body;
    }

    return (void*)alloc_def(name, args, body);
}

AST_Node *parse_stmt(Lexer *l) {
    AST_Node *node = NULL;
    
    switch (l->cur.kind) {
        case TOKEN_KW_DEF: {
            node = parse_def(l);
        } break;

        default: {
            node = (void*)alloc_error(ERROR_UNEXPECTED_TOKEN);
        } break;
    }
    
    return node;
}

AST_Node *parse(Lexer *l) {
    switch (l->cur.kind) {
        case TOKEN_KW_DEF: {
            return parse_stmt(l);
        }

        default: {
            return parse_expr(l, 0);
        }
    }
}