/**
* @file expr_stack.c
* @brief test for symtable functions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#include "expr_stack.h"

#include <stdlib.h>

ExprStack* stack_init()
{
    ExprStack* stack = malloc(sizeof(ExprStack));
    if (stack == NULL)
    {
        fprintf(stderr, "Error allocating stack\n");
        exit(99);
    }

    stack->top = malloc(sizeof(StackElem));
    if (stack->top == NULL)
    {
        fprintf(stderr, "Error allocating stack\n");
        exit(99);
    }
    stack->top->token = malloc(sizeof(Token));
    if (stack->top->token == NULL)
    {
        fprintf(stderr, "Error allocating token\n");
        exit(99);
    }
    stack->top->token->type = TOKEN_EOL; // insert $ to stack top, for precedence analysis
    stack->top->next = NULL;
    stack->currElem = stack->top;

    return stack;
}

void stack_push(ExprStack* stack, Token* token)
{
    if (stack == NULL || stack->top == NULL || token == NULL)
    {
        fprintf(stderr, "Error pushing to stack\n");
        exit(99);
    }
    StackElem* newElem = malloc(sizeof(StackElem));
    if (newElem == NULL)
    {
        fprintf(stderr, "Error pushing to stack\n");
        exit(99);
    }
    newElem->token = token;
    newElem->next = stack->top;
    stack->top = newElem;
}

void stack_push_after(ExprStack* stack, Token* token)
{
    if (stack == NULL || stack->top == NULL || token == NULL || stack->top->next == NULL)
    {
        fprintf(stderr, "Error pushing to stack\n");
        exit(99);
    }
    StackElem* newElem = malloc(sizeof(StackElem));
    if (newElem == NULL)
    {
        fprintf(stderr, "Error pushing to stack\n");
        exit(99);
    }
    newElem->token = token;
    newElem->next = stack->top->next;
    stack->top->next = newElem;
}

StackElem* stack_pop(ExprStack* stack)
{
    if (stack == NULL || stack->top == NULL)
    {
        fprintf(stderr, "Error popping from stack\n");
        exit(99);
    }
    StackElem* elem = stack->top;
    stack->top = stack->top->next;
    return elem;
}

Expr* expr_init()
{
    Expr* newExpr = malloc(sizeof(Expr));
    if (newExpr == NULL)
    {
        fprintf(stderr, "Error allocating new expr\n");
        exit(99);
    }
    newExpr->count = 0;
    return newExpr;
}

Expr* stack_pop_expr(ExprStack* stack)
{
    Expr* newExpr = expr_init();
    if (stack == NULL ||stack->top == NULL || newExpr == NULL)
    {
        fprintf(stderr, "Error popping from stack\n");
        exit(99);
    }
    if (stack->top->token->type != TOKEN_GREATER)
    {
        return NULL;
    }
    Token *tracker = stack->top->token;
    int i = 0;
    while (tracker->type != TOKEN_LESS)
    {
        if (stack->top == NULL)
        {
            fprintf(stderr, "Error popping from stack\n");
            exit(99);
        }

        newExpr->exprElems[i] = *stack_pop(stack);
        tracker = stack->top->token;
        i++;
        newExpr->count++;
    }
    newExpr->exprElems[i] = *stack_pop(stack); // pop >
    return newExpr;
}

StackElem* stack_top(ExprStack* stack)
{
    if (stack == NULL || stack->top == NULL) // stack top should contain $ when empty
    {
        fprintf(stderr, "Error accessing stack\n");
        exit(99);
    }
    return stack->top;
}
void stack_destroy(ExprStack* stack)
{
    if (stack == NULL)
    {
        fprintf(stderr, "Error destroying stack\n");
        exit(99);
    }
    StackElem* elem;
    while (stack->top != NULL)
    {
        elem = stack->top;
        stack->top = stack->top->next;

        if (elem != NULL)
        {
            free(elem->token);
            free(elem);
        }
    }
    free(stack);
}

void expr_destroy(Expr* expr)
{
    if (expr == NULL)
    {
        fprintf(stderr, "Error destroying expr\n");
        exit(99);
    }

    for (int i = 0; i < expr->count; i++)
    {
        if (expr->exprElems[i].token != NULL)
        {
            free(expr->exprElems[i].token);
        }
    }
    free(expr);
}