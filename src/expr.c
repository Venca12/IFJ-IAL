/**
* @file expr.c
* @brief parsing of expressions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#include "../src/expr.h"

#include <stdlib.h>

AstNode *expr_parse(Parser* p)
{
    AstNode *node = NULL;
    Token input = p->tok;
    ExprStack* stack = stack_init(); // initialise stack with $(EOL) on top
    //while (stack->top->token != "$E")
    //{...}
    parser_next(p);
    input = p->tok;

    //switch (precedenceTable[][])
    return node;
}

/**
 *
 * @brief checks if the minus is unary or binary for correct node creation
 */
bool is_unary_minus(ExprStack stack)
{
    StackElem elem = *stack.top->next;
    if (elem.operator == PREC_MINUS )
    {
        if (elem.next->operator == PREC_LESS) // -E   <== <-<i>> / $<-<(i-i>)>>
        {
            return true;
        }
    }
    return false; // E - E
}

StackElem *get_stack_elem(Parser* p, ExprStack* stack, Token token)
{
    int line = p->tok.line;
    StackElem* elem = malloc(sizeof(StackElem));
    if(elem == NULL)
    {
        fprintf(stderr,"error in expression parsing");
        exit(99);
    }
    elem->next = NULL;

    switch (token.type)
    {
    case TOKEN_IDENTIFIER:
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TOKEN;
        elem->node = ast_id(token.value.text, line);
        break;
    case TOKEN_PLUS:
        elem->operator =  PREC_PLUS;
        elem->type = EXPR_TOKEN;
        elem->node = ast_binary(PREC_MINUS, NULL,NULL, line);
        break;
    case TOKEN_MINUS:
        elem->operator =  PREC_MINUS;
        elem->type = EXPR_TOKEN;

        if (is_unary_minus(*stack))
        {
            elem->node = ast_unary(PREC_MINUS, NULL, line); // just -
        }
        else
        {
            elem->node = ast_binary(PREC_MINUS, NULL,NULL, line);
        }
        break;
    case TOKEN_STAR:
        elem->operator = PREC_STAR;
        elem->type = EXPR_TOKEN;
        elem->node = ast_binary(PREC_STAR, NULL,NULL, line);
        break;
    case TOKEN_DIVIDE:
        elem->operator = PREC_DIVIDE;
        elem->type = EXPR_TOKEN;
        elem->node = ast_binary(PREC_DIVIDE, NULL,NULL, line);
        break;
    case TOKEN_EQUAL:
        elem->operator = PREC_EQUAL;
        elem->type = EXPR_TOKEN;
        elem->node = ast_binary(PREC_EQUAL, NULL,NULL, line);
        break;
    case TOKEN_NOT_EQUAL:
        elem->operator = PREC_NOT_EQUAL;
        elem->type = EXPR_TOKEN;
        elem->node = ast_binary(PREC_NOT_EQUAL, NULL,NULL, line);
        break;
    case TOKEN_LESS:
        elem->operator = PREC_LESS;
        elem->type = EXPR_TOKEN;
        elem->node = ast_binary(PREC_LESS, NULL,NULL, line);
        break;
    case TOKEN_LESS_EQUAL:
        elem->operator = PREC_LESS_EQUAL;
        elem->type = EXPR_TOKEN;
        elem->node = ast_binary(PREC_LESS_EQUAL, NULL,NULL, line);
        break;
    case TOKEN_GREATER:
        elem->operator = PREC_GREATER;
        elem->type = EXPR_TOKEN;
        elem->node = ast_binary(PREC_GREATER, NULL,NULL, line);
        break;
    case TOKEN_GREATER_EQUAL:
        elem->operator = PREC_GREATER_EQUAL;
        elem->type = EXPR_TOKEN;
        elem->node = ast_binary(PREC_GREATER_EQUAL, NULL,NULL, line);
        break;
    case TOKEN_LEFT_PAREN:
        elem->operator = PREC_LEFT_PAREN;
        elem->type = EXPR_BRACE;
        break;
    case TOKEN_RIGHT_PAREN:
        elem->operator = PREC_RIGHT_PAREN;
        elem->type = EXPR_BRACE;
        break;
    case TOKEN_EOL:
        elem->operator = PREC_EOL;
        elem->type = EXPR_TOKEN;
        break;
    case TOKEN_NOT:
        elem->operator = PREC_NOT;
        elem->type = EXPR_TOKEN;
        elem->node = ast_unary(PREC_NOT, NULL, line);
        break;
    case TOKEN_AND:
        elem->operator = PREC_AND;
        elem->type = EXPR_TOKEN;
        elem->node = ast_binary(PREC_AND, NULL,NULL, line);
        break;
    case TOKEN_OR:
        elem->operator = PREC_OR;
        elem->type = EXPR_TOKEN;
        elem->node = ast_binary(PREC_OR, NULL,NULL, line);
        break;
    case TOKEN_NUMBER_INT:
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TOKEN;
        elem->node = ast_int_lit(token.value.intValue ,line);
        break;
    case TOKEN_NUMBER_DOUBLE:
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TOKEN;
        elem->node = ast_double_lit(token.value.doubleValue ,line);
        break;
    case TOKEN_STRING:
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TOKEN;
        elem->node = ast_string_lit(token.value.text ,line);
        break;
    case TOKEN_KW_TRUE:
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TOKEN;

        break;
    case TOKEN_KW_FALSE:
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TOKEN;
        break;
    default:
        elem->operator =  ' ';
        break;
    }
    return elem;
}

