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

/**
 * @brief stack implemented via linked list that is used for storing non terminals
 */
typedef struct stackElem StackElem;
typedef struct expr Expr;

typedef enum
{
    EXPR_TERMINAL, // i, +, $, ...
    EXPR_NON_TERMINAL, // E
    EXPR_SIGN, // <, >
    EXPR_BRACE // to put < instead of ( and > of )

}StackElemType;

struct stackElem
{
    AstNode* node;
    StackElemType type;
    PrecOp operator;
    StackElem* next;
};
typedef struct
{
    StackElem* top;
    StackElem* currElem;
}ExprStack;

ExprStack* stack_init();
/**
 *
 * @brief push new element to top of stack
 */
void stack_push(ExprStack* stack, StackElem* elem);
/**
 *
 * @brief push new element after top token of stack
 */
void stack_push_after(ExprStack* stack, StackElem* elem);
StackElem* stack_pop(ExprStack* stack);
StackElem* stack_top_terminal(ExprStack* stack);
/**
 *
 * @brief destroy stack while keeping nodes alive
 */
void stack_destroy(ExprStack* stack);


#endif //IFJ26_EXPR_STACK_H
