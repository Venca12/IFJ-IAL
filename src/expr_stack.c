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

    stack->top = malloc(sizeof(ExprElem));
    if (stack->top == NULL)
    {
        fprintf(stderr, "Error allocating stack\n");
        exit(99);
    }
    stack->top->token = malloc(sizeof(Token));
    stack->top->token->type = TOKEN_EOL; // insert $ to stack top, for precedence analysis
    stack->top->next = NULL;
    stack->currElem = stack->top;

    return stack;
}
