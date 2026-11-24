/**
* @file expr.c
* @brief parsing of expressions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#include "../src/expr.h"
#include <stdlib.h>

bool expr_tokens_incoming(Token token, bool inBraces)
{
    TokenType endTokens[8] = {TOKEN_EOL, TOKEN_KW_THEN, TOKEN_KW_DO, TOKEN_KW_ELSE,
                             TOKEN_COMMA, TOKEN_SEMICOLON, TOKEN_DEDENT, TOKEN_EOF};

    if (inBraces && token.type == TOKEN_EOL)
    {
        return true;
    }

    for (int i = 0; i < 8; i++)
    {
        if (token.type == endTokens[i])
        {
            return false;
        }
    }
    return true;
}

AstNode *expr_parse(Parser *p)
{
    // printf("before expr\n");
    ExprStack *stack = stack_init(); // initialise stack with $(EOL) on top

    StackElem *input = get_stack_elem(p, stack, p->tok);
    StackElem stackTerminal;
    bool inBraces = false; // EOL inside () do not end the expression
    bool tokensIncoming = true;

    do
    {
        if (p->tok.type == TOKEN_EOL) // skip EOL token when inside ()
        {
            // printf("parser next\n");
            parser_next(p);
        }

        if (p->tok.type == TOKEN_IDENTIFIER && p->nextTok.type == TOKEN_LEFT_PAREN) // id( --> function
        {
            input->node = parser_parse_call(p);
            input->type = EXPR_NON_TERMINAL;
            input->next = NULL;
            stack_push(&stack, input); // push E containing function call node

            if (expr_tokens_incoming(p->tok, inBraces)) // get next token if the expression continues
            {
                parser_next(p);
                input = get_stack_elem(p, stack, p->tok);
            }
        }

        tokensIncoming = expr_tokens_incoming(p->tok, inBraces);
        stackTerminal = *stack_top_terminal(stack);


        switch (precedenceTable[stackTerminal.operator][input->operator])
        {
        case '<':
            StackElem *elemLess = malloc(sizeof(StackElem));
            if (elemLess == NULL)
            {
                fprintf(stderr, "error in expression parsing");
                exit(99);
            }
            // printf("< in expr \n");
            elemLess->operator = PREC_LESS;
            elemLess->type = EXPR_SIGN;
            elemLess->next = NULL;

            stack_push_after(&stack, elemLess); // push < and skip all non tokens
        case '=':
            if (tokensIncoming)
            {
                if (input->operator == PREC_LEFT_PAREN)
                {
                    inBraces = true;
                }
                else if(input->operator == PREC_RIGHT_PAREN)
                {
                    inBraces = false;
                }

                stack_push(&stack, input);
                parser_next(p);
                input = get_stack_elem(p, stack, p->tok);
            }
            else
            {
                Token endToken;
                endToken.type = TOKEN_EOL;
                input = get_stack_elem(p, stack, endToken);
            }
            // printf("= after push\n");
            break;
        case '>':
            StackElem *elemGreat = malloc(sizeof(StackElem));
            if (elemLess == NULL)
            {
                fprintf(stderr, "error in expression parsing");
                exit(99);
            }
            // printf("> before reduction\n");
            elemGreat->operator = PREC_GREATER;
            elemGreat->type = EXPR_SIGN;
            elemGreat->next = NULL;
            stack_push(&stack, elemGreat); // enclose inner expression

            stack_push(&stack, reduce_expr(stack)); // reduce inner expression and push back to stack
            // printf("> after reduction\n");

            break;
        default:
            parser_error(p, 2, "Syntax error");
        }
    } while (!stack_has_end_expression(stack, tokensIncoming));
//while (stack->top->operator == PREC_EOL);
    return stack->top->node;
}

/**
 *
 * @brief checks if the minus is unary or binary for correct node creation
 */
bool is_unary_minus(ExprStack stack)
{
    StackElem elem = *stack.top->next;
    if (elem.operator == PREC_MINUS)
    {
        // -E   <== <-<i>> / $<-<(i-i>)>>
        if (elem.next->operator == PREC_LESS) // no matter if < is sign or operator, the minus will in both cases be unary -> <E < <-E>> && $<-E>
        {
            return true;
        }
    }
    return false; // E - E
}

StackElem *get_stack_elem(Parser *p, ExprStack *stack, Token token)
{
    unsigned line = p->tok.line;
    StackElem *elem = malloc(sizeof(StackElem));
    if (elem == NULL)
    {
        parser_error(p, 2, "Syntax error");
    }
    elem->next = NULL;

    switch (token.type)
    {
    case TOKEN_IDENTIFIER:
        if (p->nextTok.type == TOKEN_LEFT_PAREN) // function call
        {
            elem->type = EXPR_NON_TERMINAL;
            elem->node = parser_parse_call(p); // type control for return type?
            break;
        }
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_id(token.value.text, line);
        break;
    case TOKEN_PLUS:
        elem->operator = PREC_PLUS;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_PLUS, NULL,NULL, line);
        break;
    case TOKEN_MINUS:
        elem->operator = PREC_MINUS;
        elem->type = EXPR_TERMINAL;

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
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_STAR, NULL,NULL, line);
        break;
    case TOKEN_DIVIDE:
        elem->operator = PREC_DIVIDE;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_DIVIDE, NULL,NULL, line);
        break;
    case TOKEN_EQUAL:
        elem->operator = PREC_EQUAL;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_EQUAL, NULL,NULL, line);
        break;
    case TOKEN_NOT_EQUAL:
        elem->operator = PREC_NOT_EQUAL;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_NOT_EQUAL, NULL,NULL, line);
        break;
    case TOKEN_LESS:
        elem->operator = PREC_LESS;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_LESS, NULL,NULL, line);
        break;
    case TOKEN_LESS_EQUAL:
        elem->operator = PREC_LESS_EQUAL;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_LESS_EQUAL, NULL,NULL, line);
        break;
    case TOKEN_GREATER:
        elem->operator = PREC_GREATER;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_GREATER, NULL,NULL, line);
        break;
    case TOKEN_GREATER_EQUAL:
        elem->operator = PREC_GREATER_EQUAL;
        elem->type = EXPR_TERMINAL;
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
        elem->type = EXPR_TERMINAL;
        break;
    case TOKEN_NOT:
        elem->operator = PREC_NOT;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_unary(PREC_NOT, NULL, line);
        break;
    case TOKEN_AND:
        elem->operator = PREC_AND;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_AND, NULL,NULL, line);
        break;
    case TOKEN_OR:
        elem->operator = PREC_OR;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_OR, NULL,NULL, line);
        break;
    case TOKEN_NUMBER_INT:
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_int_lit(token.value.intValue, line);
        break;
    case TOKEN_NUMBER_DOUBLE:
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_double_lit(token.value.doubleValue, line);
        break;
    case TOKEN_STRING:
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_string_lit(token.value.text, line);
        break;
    case TOKEN_KW_TRUE:
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_bool_lit(true, line);
        break;
    case TOKEN_KW_FALSE:
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_bool_lit(false, line);
        break;
    default:
        elem->operator = ' ';
        break;
    }
    return elem;
}

StackElem *reduce_expr(ExprStack *stack)
{
    if (stack->top->operator != PREC_GREATER) // if there is no closed expression there is nothing to pop
    {
        return NULL;
    }
    StackElem *elem = stack->top; // reduced expression
    StackElem *elemBuffer = elem; // for tracking elements out of stack (right side of operators)
    bool inExpr = true;

    while (inExpr) // go from > to <  *could be while true
    {
        if (elemBuffer->operator == ' ') // syntax error
        {
            fprintf(stderr, "error in precedence analysis");
            exit(2);
        }

        // free ) and <> as they are not needed for node creation
        if (elemBuffer->type == EXPR_SIGN ||elem->operator == PREC_RIGHT_PAREN)
        {
            if (elemBuffer->operator == PREC_LESS) // elem = reduced E, frees < and returns inner expression node
            {
                stack->top = elemBuffer->next;
                free(elemBuffer); // () and <> should have uninitialised nodes
                inExpr = false; // maybe set elem-> next to NULL
                break;
            }
            // printf("deleted >\n");
            //elemBuffer = elem;
            elemBuffer = stack_pop(stack); // move to next element
            free(elemBuffer); // () and <> should have uninitialised nodes
            elem = stack->top;
            elemBuffer = elem;
            continue;
        }

        if (elem->next->operator == PREC_LESS) // just <i>
        {
            elemBuffer = elem->next;
            continue; // goes to <
        }

        if (elem->type == EXPR_NON_TERMINAL) // top->E
        {
            if (elem->next->operator == PREC_LEFT_PAREN) // (E) = E
            {
                elem = stack_pop(stack); // E
                elemBuffer = stack_pop(stack); // (
                free(elemBuffer); // free (
                elemBuffer = stack_pop(stack); // <
                continue;
            }
            elemBuffer = stack_pop(stack); // E
            //free(elem);
            elem = stack_pop(stack); // <
            continue;
        }

        if (elem->node->kind == AST_UNARY)
        {
            if (elemBuffer->type == EXPR_NON_TERMINAL) // op + E
            {
                elem->node->unaryOp.expr = elemBuffer->node;
            }
            else
            {
                fprintf(stderr, "invalid syntax");
                exit(2);
            }
            elemBuffer = stack_pop(stack); // assume <
        }
        else if (elem->node->kind == AST_BINARY) // E + op + E
        {
            if (elemBuffer->type == EXPR_NON_TERMINAL)
            {
                elem->node->binaryOp.rNode = elemBuffer->node;
                free(elemBuffer);
                elemBuffer = stack_pop(stack); // elem still points to binary operator
                // elemBuffer = stack_pop(stack); // E
            }
            else
            {
                fprintf(stderr, "invalid syntax");
                exit(2);
            }

            if (elemBuffer->type == EXPR_NON_TERMINAL)
            {
                elem->node->binaryOp.lNode = elemBuffer->node; // E-
                free(elemBuffer);
            }
            else
            {
                fprintf(stderr, "invalid syntax");
                exit(2);
            }

            elemBuffer = stack_pop(stack); // assume <
        }
    }
    elem->type = EXPR_NON_TERMINAL;
    return elem;
}