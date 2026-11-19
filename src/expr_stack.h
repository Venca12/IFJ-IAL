/**
* @file expr_stack.h
* @brief stack for precedence analysis of expressions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */
#ifndef IFJ26_EXPR_STACK_H
#define IFJ26_EXPR_STACK_H

#include "../src/ast.h"
#include <stdbool.h>
#include "../src/lexer.h"

/**
 * @brief stack implemented via linked list that is used for storing non terminals
 */
typedef struct exprElem ExprElem;
struct exprElem
{
    //AstNode** node;
    Token* token;
    ExprElem* next;
    bool isExpr; // should be used for precedence analysis?
};

typedef struct
{
    ExprElem* top;
    ExprElem* currElem;
}ExprStack;

ExprStack* stack_init();
void stack_push(ExprStack* stack, AstNode* node);
void stack_push_after(ExprStack* stack, AstNode* node);
Token* stack_pop(ExprStack* stack);
Token* stack_top(ExprStack* stack);
void stack_destroy(ExprStack* stack);


#endif //IFJ26_EXPR_STACK_H
