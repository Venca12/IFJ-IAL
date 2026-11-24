/**
* @file expr_stack.c
* @brief test for symtable functions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#include "expr_stack.h"
#include <stdlib.h>

//TODO: check if it's possible to make stack->top not a pointer
// no malloc other than stack struct, $ will be placed on top in expr.c when parsing starts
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

    stack->top->type = EXPR_TERMINAL; // insert $ to stack top, for precedence analysis, $ does not need a node
    stack->top->operator = PREC_EOL;
    stack->top->next = NULL;

    return stack;
}

void stack_push(ExprStack** stack, StackElem* elem)
{
    if (stack == NULL )
    {
        fprintf(stderr, "Error stack is null\n");
        exit(99);
    }
    if ((*stack)->top == NULL )
    {
        fprintf(stderr, "Error top null\n");
        exit(99);
    }
    if (elem == NULL)
    {
        fprintf(stderr, "Error elem null\n");
        exit(99);
    }
    elem->next = (*stack)->top;
    (*stack)->top = elem;
}

void stack_push_after(ExprStack** stack, StackElem* elem) // push < left of E, if there are any
{
    if (stack == NULL )
    {
        fprintf(stderr, "Error pushing to stack in push after\n");
        exit(99);
    }
    if ((*stack)->top == NULL )
    {
        fprintf(stderr, "Error top is null in push after\n");
        exit(99);
    }
    if (elem == NULL )
    {
        fprintf(stderr, "Error elem is null in push after\n");
        exit(99);
    }
    if ((*stack)->top->type == EXPR_NON_TERMINAL)
    {
        elem->next = (*stack)->top->next;
        (*stack)->top->next = elem;
    }
    else
    {
        stack_push(stack, elem);
    }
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

StackElem* stack_create_non_token(AstNode* node)
{
    if (node == NULL)
    {
        fprintf(stderr, "Error creating stack elem\n");
        exit(99);
    }

    StackElem* elem = malloc(sizeof(StackElem));
    if (elem == NULL)
    {
        fprintf(stderr, "Error creating stack elem\n");
        exit(99);
    }

    elem->node = node;
    elem->next = NULL;
    elem->type = EXPR_NON_TERMINAL;
    return elem;
}

StackElem* stack_top_terminal(ExprStack* stack)
{
    if (stack == NULL || stack->top == NULL) // stack top should contain $ when empty
    {
        fprintf(stderr, "Error accessing stack\n");
        exit(99);
    }
    StackElem* elem = stack->top;
    while (elem != NULL)
    {
        if (elem->type == EXPR_TERMINAL || elem->type == EXPR_BRACE)
        {
            return elem;
        }
        elem = elem->next;
    }
    return NULL;
}

bool stack_has_end_expression(ExprStack* stack, bool newTokensIncoming) // expression parsing should stop when the only elements on stack are $E
{
    if (newTokensIncoming)
    {
        return false;
    }

    StackElem *elem = stack->top;

    if (elem->type == EXPR_NON_TERMINAL && elem->next->operator == PREC_EOL)
    {
        return true;
    }
    return false;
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
            elem->next = NULL;
            free(elem);
        }
    }
    free(stack);
}