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
    EXPR_TERMINAL,     // i, +, $, ...
    EXPR_NON_TERMINAL, // E (node with enclosed expression)
    EXPR_SIGN,         // <, > (to differentiate from operators <, >)
    EXPR_BRACE         // for deleting (, ) terminals

} StackElemType;

struct stackElem
{
    AstNode *node;
    StackElemType type;
    PrecOp operator;
    StackElem *next;
};
typedef struct
{
    StackElem *top;
} ExprStack;

ExprStack *stack_init();
/**
 *
 * @brief push new element to top of stack
 */
void stack_push(ExprStack **stack, StackElem *elem);
/**
 *
 * @brief push new element after top terminal of stack
 */
void stack_push_after(ExprStack **stack, StackElem *elem);
StackElem *stack_pop(ExprStack *stack);
/**
 *
 * @brief returns topmost terminal, used for correct '<' placement
 */
StackElem *stack_top_terminal(const ExprStack *stack);
/**
 *
 * @brief destroy stack while keeping nodes alive
 */
void stack_destroy(ExprStack *stack);

/**
 *
 * @brief if the only two elements in stack are $E, then the expression parsing should end and E will be returned
 */
bool stack_has_end_expression(const ExprStack *stack, bool newTokensIncoming);
#endif // IFJ26_EXPR_STACK_H
