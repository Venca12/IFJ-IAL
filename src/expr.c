/**
* @file expr.c
* @brief precedence analysis of expressions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#include "../src/expr.h"

AstNode *expr_parse(Parser *p)
{
    AstNode *node = NULL;
    Token input;
    ExprStack* stack = stack_init();
    //while (stack.top != "$E")
    //{...}
    //input = fetch(p);

    //switch (precedenceTable[][])
    return node;
}

// PrecOp get_prec_operator(Token token)
// {
//     switch (token.type)
//     {
//
//     }
// }