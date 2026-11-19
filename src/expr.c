/**
* @file expr.c
* @brief parsing of expressions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#include "../src/expr.h"

AstNode *expr_parse(Parser *p)
{
    AstNode *node = NULL;
    Token input = p->tok;
    ExprStack* stack = stack_init(); // initialise stack with $(EOL) on top
    //while (stack->top->token != "$E")
    //{...}
    parser_next(p);
    input = p->tok;

    //switch (precedenceTable[][])
    return node;
}

PrecOp get_prec_operator(Token token)
{
    switch (token.type)
    {
        case TOKEN_IDENTIFIER:
            return PREC_IDENTIFIER;
        case TOKEN_PLUS:
            return PREC_PLUS;
        case TOKEN_MINUS:
            return PREC_MINUS;
        case TOKEN_STAR:
            return PREC_STAR;
        case TOKEN_DIVIDE:
            return PREC_DIVIDE;
        case TOKEN_EQUAL:
            return PREC_EQUAL;
        case TOKEN_NOT_EQUAL:
            return PREC_NOT_EQUAL;
        case TOKEN_LESS:
            return PREC_LESS;
        case TOKEN_LESS_EQUAL:
            return PREC_LESS_EQUAL;
        case TOKEN_GREATER:
            return PREC_GREATER;
        case TOKEN_GREATER_EQUAL:
            return PREC_GREATER_EQUAL;
        case TOKEN_LEFT_PAREN:
            return PREC_LEFT_PAREN;
        case TOKEN_RIGHT_PAREN:
            return PREC_RIGHT_PAREN;
        case TOKEN_EOL:
            return PREC_EOL;
        case TOKEN_NOT:
            return PREC_NOT;
        case TOKEN_AND:
            return PREC_AND;
        case TOKEN_OR:
            return PREC_OR;
        default:
            return ' ';
    }
}