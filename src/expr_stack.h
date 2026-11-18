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
typedef struct stackElem StackElem;
struct stackElem
{
    //AstNode** node;
    Token* token;
    StackElem* next;
    bool isExpr; // should be used for precedence analysis?
};

typedef struct
{
    StackElem* top;
    StackElem* currElem;
}ExprStack;

typedef struct
{
    StackElem* exprElems;
    int count;
}Expr;

ExprStack* stack_init();
/**
 *
 * @brief push new element to top of stack
 */
void stack_push(ExprStack* stack, Token* token);
/**
 *
 * @brief push new element after top element of stack
 */
void stack_push_after(ExprStack* stack, Token* token);
StackElem* stack_pop(ExprStack* stack);
/**
 *
 * @brief pop whole inner expression between <>
 */
Expr* stack_pop_expr(ExprStack* stack);
StackElem* stack_top(ExprStack* stack);
void stack_destroy(ExprStack* stack);


#endif //IFJ26_EXPR_STACK_H
