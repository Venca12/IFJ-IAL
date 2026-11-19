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
    stack->top->exprToken.token = malloc(sizeof(Token));
    if (stack->top->exprToken.token == NULL)
    {
        fprintf(stderr, "Error allocating token\n");
        exit(99);
    }
    stack->top->exprToken.token->type = TOKEN_EOL; // insert $ to stack top, for precedence analysis
    stack->top->next = NULL;
    stack->currElem = stack->top;

    return stack;
}

void stack_push(ExprStack* stack, StackElem* elem)
{
    if (stack == NULL || stack->top == NULL || elem == NULL)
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

    if (elem->isExpr)
    {
        newElem->exprToken.expr = elem->exprToken.expr;
    }
    else
    {
        newElem->exprToken.token = elem->exprToken.token;
    }
    newElem->next = stack->top;
    stack->top = newElem;
}

void stack_push_after(ExprStack* stack, StackElem* elem)
{
    if (stack == NULL || stack->top == NULL || elem == NULL || stack->top->next == NULL)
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

    if (elem->isExpr)
    {
        newElem->exprToken.expr = elem->exprToken.expr;
    }
    else
    {
        newElem->exprToken.token = elem->exprToken.token;
    }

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
    //TODO: make sure that pop skips expression enclosing help tokens >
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
    if (stack->top->exprToken.token->type != TOKEN_GREATER) // if there is no closed expression there is nothing to pop
    {
        return NULL;
    }

    Token *tracker = stack->top->exprToken.token; // start from >
    int i = 0;

    while (tracker->type != TOKEN_LESS) // go from > to <
    {
        newExpr->exprElems[i] = *stack_pop(stack);

        if (!newExpr->exprElems[i].isExpr)
        {
            tracker = stack->top->exprToken.token;
        }

        i++;
        newExpr->count++;

        if (stack->top == NULL)
        {
            fprintf(stderr, "Error popping from stack\n");
            exit(99);
        }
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
            if (elem->isExpr)
            {
                free(elem->exprToken.expr);
            }
            else
            {
                free(elem->exprToken.token);
            }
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
        if (expr->exprElems[i].isExpr)
        {
            if (expr->exprElems[i].exprToken.expr != NULL)
            {
                free(expr->exprElems[i].exprToken.expr);
            }
        }
        else
        {
            if (expr->exprElems[i].exprToken.token != NULL)
            {
                free(expr->exprElems[i].exprToken.token);
            }
        }
    }
    free(expr);
}