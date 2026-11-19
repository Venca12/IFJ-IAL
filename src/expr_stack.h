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
#include "expr.h"

/**
 * @brief stack implemented via linked list that is used for storing non terminals
 */
typedef struct stackElem StackElem;
typedef struct expr Expr;

struct stackElem
{
    //AstNode** node;
    bool isExpr; // for choosing union member
    struct
    {
        union
        {
            Token* token;
            Expr* expr;
        };
    }exprToken;
    StackElem* next;
};

typedef struct
{
    StackElem* top;
    StackElem* currElem;
}ExprStack;

struct expr // could be changed to just AstNode?
{
    StackElem* exprElems;
    AstNode* node;
    int count;
};

ExprStack* stack_init();
/**
 *
 * @brief push new element to top of stack
 */
void stack_push(ExprStack* stack, StackElem* elem);
/**
 *
 * @brief push new element after top element of stack
 */
void stack_push_after(ExprStack* stack, StackElem* elem);
Expr* expr_init();
StackElem* stack_pop(ExprStack* stack);
/**
 *
 * @brief pop whole inner expression between <>
 */
Expr* stack_pop_expr(ExprStack* stack);
StackElem* stack_top(ExprStack* stack);
void stack_destroy(ExprStack* stack);


#endif //IFJ26_EXPR_STACK_H
