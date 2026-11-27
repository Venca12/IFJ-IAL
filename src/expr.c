/**
 * @file expr.c
 * @brief parsing of expressions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#include "../src/expr.h"
#include <stdlib.h>

// check if expr should still ask for tokens or start reducing only what is on stack
static bool expr_tokens_incoming(const Token token, bool inBraces)
{
    // tokens that signify the end of expression
    const TokenType endTokens[9] = {TOKEN_EOL,       TOKEN_KW_THEN, TOKEN_KW_DO, TOKEN_KW_ELSE, TOKEN_COMMA,
                                    TOKEN_SEMICOLON, TOKEN_DEDENT,  TOKEN_EOF,   TOKEN_KW_IF};

    if (inBraces != 0 && token.type == TOKEN_EOL) // ignore EOL inside braces
    {
        return true;
    }
    if (inBraces == 0 && token.type == TOKEN_RIGHT_PAREN) // expression is inside function call (there is no left brace)
    {
        return false;
    }

    for (int i = 0; i < 9; i++) // check if current token ending the expression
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
    ExprStack *stack = stack_init(); // initialise stack with $(EOL) on top
    StackElem *input = get_stack_elem(p, stack, p->tok);

    if (input->operator == ' ')
    {
        parser_error(p, 2, "Expression syntax error");
        stack_destroy(stack);
        return NULL;
    }

    StackElem stackTerminal;    // get top terminal from stack
    int bracesDepth = 0;        // EOL inside () do not end the expression
    bool tokensIncoming = true; // for tracking if expr_parse should ask for more tokens

    do
    {
        if (input->operator == ' ') // empty cell in precedence table
        {
            parser_error(p, 2, "Expression syntax error");
            stack_destroy(stack);
            return NULL;
        }
        if (bracesDepth > 0 && p->tok.type == TOKEN_EOL) // skip EOL token when inside ()
        {
            parser_next(p);
        }

        tokensIncoming = expr_tokens_incoming(p->tok, bracesDepth);

        stackTerminal = *stack_top_terminal(stack);

        if (input->operator == PREC_IDENTIFIER) // check if there are 2 non-operators(excluding left brace because of
                                                // function calls) one after the other (by, until,...)
        {
            if (stack->top->type == EXPR_NON_TERMINAL || stack->top->operator == PREC_IDENTIFIER ||
                stack->top->operator == PREC_RIGHT_PAREN)
            {
                tokensIncoming = false;

                // push $ and start finishing expression parsing
                Token endToken;
                endToken.type = TOKEN_EOL;
                endToken.line = p->tok.line;
                endToken.value.text = NULL;

                input = get_stack_elem(p, stack, endToken);
            }
        }
        if (input->operator == PREC_LEFT_PAREN && p->nextTok.type == TOKEN_RIGHT_PAREN) // detect Unit in expression
        {
            parser_error(p, 2, "Expression syntax error");
            stack_destroy(stack);
            return NULL;
        }

        switch (
            precedenceTable[stackTerminal.operator][input->operator]) // compare input token with top terminal on stack
        {
        case '<': {
        }
            StackElem *elemLess = malloc(sizeof(StackElem));
            if (elemLess == NULL)
            {
                parser_error(p, 2, "Expression syntax error");
                stack_destroy(stack);
                return NULL;
            }

            // push < to start enclosing inner expression
            elemLess->operator = PREC_LESS;
            elemLess->type = EXPR_SIGN;
            elemLess->next = NULL;

            stack_push_after(&stack, elemLess); // push < and skip all non tokens
        case '=':                               // fall through here from '<' to push input to stack
            if (tokensIncoming)
            {
                if (input->operator == PREC_LEFT_PAREN)
                {
                    ++bracesDepth;
                }
                else if (input->operator == PREC_RIGHT_PAREN)
                {
                    if (bracesDepth > 0)
                    {
                        --bracesDepth;
                    }
                }

                stack_push(&stack, input);

                // function call check
                if (input->operator == PREC_IDENTIFIER && input->node == NULL) // id(
                {
                    input->node = parser_parse_call(p); // adds call node
                    if (input->node == NULL)
                    {
                        parser_error(p, 2, "Expression syntax error");
                        stack_destroy(stack);
                        return NULL;
                    }
                }
                else
                {
                    parser_next(p);
                }
                input = get_stack_elem(p, stack, p->tok); // transform input token into stackElem
            }
            else
            {
                // push $ and start finishing expression parsing
                Token endToken;
                endToken.type = TOKEN_EOL;
                endToken.line = p->tok.line;
                endToken.value.text = NULL;
                input = get_stack_elem(p, stack, endToken);
            }
            break;
        case '>': {
        }
            StackElem *elemGreat = malloc(sizeof(StackElem));
            if (elemGreat == NULL)
            {
                parser_error(p, 2, "Expression syntax error");
                stack_destroy(stack);
                return NULL;
            }

            // push > to enclose inner expression
            elemGreat->operator = PREC_GREATER;
            elemGreat->type = EXPR_SIGN;
            elemGreat->next = NULL;
            stack_push(&stack, elemGreat);

            StackElem *reduced = reduce_expr(
                stack, p); // if there is a rule for the expression between<>, reduce it and return a non terminal

            if (reduced == NULL)
            {
                parser_error(p, 2, "Expression syntax error");
                stack_destroy(stack);
                return NULL;
            }

            stack_push(&stack, reduced); // push non terminal containing reduced expression to stack

            break;
        default:
            parser_error(p, 2, "Syntax error");
            stack_destroy(stack);
            return NULL;
        }
    } while (!stack_has_end_expression(stack, tokensIncoming));
    return stack->top->node;
}

/**
 *
 * @brief checks if the minus is unary or binary for correct node creation
 */
static bool is_unary_minus(ExprStack stack)
{
    const StackElem elem = *stack.top;

    // need all three because some expression could not be reduced yet
    if (elem.type == EXPR_NON_TERMINAL || elem.operator == PREC_RIGHT_PAREN || elem.operator == PREC_IDENTIFIER)
    {
        return false; // E - E
    }

    return true; // E
}

StackElem *get_stack_elem(Parser *p, const ExprStack *stack, const Token token)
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
            elem->operator = PREC_IDENTIFIER;
            elem->type = EXPR_TERMINAL;
            elem->node = NULL;
            break;
        }
        elem->operator = PREC_IDENTIFIER;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_id(token.value.text, line);
        break;
    case TOKEN_PLUS:
        elem->operator = PREC_PLUS;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_PLUS, NULL, NULL, line);
        break;
    case TOKEN_MINUS:
        elem->type = EXPR_TERMINAL;
        if (is_unary_minus(*stack))
        {
            elem->operator = PREC_UNARY_MINUS;
            elem->node = ast_unary(PREC_UNARY_MINUS, NULL, line); // just -
        }
        else
        {
            elem->operator = PREC_MINUS;
            elem->node = ast_binary(PREC_MINUS, NULL, NULL, line);
        }
        break;
    case TOKEN_STAR:
        elem->operator = PREC_STAR;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_STAR, NULL, NULL, line);
        break;
    case TOKEN_DIVIDE:
        elem->operator = PREC_DIVIDE;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_DIVIDE, NULL, NULL, line);
        break;
    case TOKEN_EQUAL:
        elem->operator = PREC_EQUAL;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_EQUAL, NULL, NULL, line);
        break;
    case TOKEN_NOT_EQUAL:
        elem->operator = PREC_NOT_EQUAL;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_NOT_EQUAL, NULL, NULL, line);
        break;
    case TOKEN_LESS:
        elem->operator = PREC_LESS;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_LESS, NULL, NULL, line);
        break;
    case TOKEN_LESS_EQUAL:
        elem->operator = PREC_LESS_EQUAL;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_LESS_EQUAL, NULL, NULL, line);
        break;
    case TOKEN_GREATER:
        elem->operator = PREC_GREATER;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_GREATER, NULL, NULL, line);
        break;
    case TOKEN_GREATER_EQUAL:
        elem->operator = PREC_GREATER_EQUAL;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_GREATER_EQUAL, NULL, NULL, line);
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
    case TOKEN_KW_THEN:
        elem->operator = PREC_EOL;
        elem->type = EXPR_TERMINAL;
        break;
    case TOKEN_KW_IF:
        elem->operator = PREC_EOL;
        elem->type = EXPR_TERMINAL;
        break;
    case TOKEN_KW_DO:
        elem->operator = PREC_EOL;
        elem->type = EXPR_TERMINAL;
        break;
    case TOKEN_KW_ELSE:
        elem->operator = PREC_EOL;
        elem->type = EXPR_TERMINAL;
        break;
    case TOKEN_COMMA:
        elem->operator = PREC_EOL;
        elem->type = EXPR_TERMINAL;
        break;
    case TOKEN_SEMICOLON:
        elem->operator = PREC_EOL;
        elem->type = EXPR_TERMINAL;
        break;
    case TOKEN_DEDENT:
        elem->operator = PREC_EOL;
        elem->type = EXPR_TERMINAL;
        break;
    case TOKEN_EOF:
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
        elem->node = ast_binary(PREC_AND, NULL, NULL, line);
        break;
    case TOKEN_OR:
        elem->operator = PREC_OR;
        elem->type = EXPR_TERMINAL;
        elem->node = ast_binary(PREC_OR, NULL, NULL, line);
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
    }
    return elem;
}

StackElem *reduce_expr(ExprStack *stack, Parser *p)
{
    if (stack->top->operator != PREC_GREATER) // if there is no closed expression there is nothing to pop
    {
        parser_error(p, 2, "Expression syntax error");
        return NULL;
    }
    StackElem *elem = stack->top; // reduced expression
    StackElem *elemBuffer = elem; // for tracking elements out of stack (right side of operators)
    bool inExpr = true;

    while (inExpr) // go from > to <  *could be while true
    {
        if (elemBuffer->operator == ' ') // syntax error
        {
            parser_error(p, 2, "Expression syntax error");
            return NULL;
        }

        // free ) and <> as they are not needed for node creation
        if (elemBuffer->type == EXPR_SIGN || elemBuffer->operator == PREC_RIGHT_PAREN)
        {
            if (elemBuffer->operator == PREC_LESS) // elem = reduced E, frees < and returns inner expression node
            {
                stack->top = elemBuffer->next;
                free(elemBuffer); // () and <> should have uninitialised nodes
                inExpr = false;   // maybe set elem-> next to NULL
                break;
            }
            // printf("deleted >\n");
            // elemBuffer = elem;
            elemBuffer = stack_pop(stack); // move to next element
            free(elemBuffer);              // () and <> should have uninitialised nodes
            elem = stack->top;
            elemBuffer = elem;
            continue;
        }

        if (elem->type == EXPR_NON_TERMINAL) // top->E
        {
            if (elem->next->operator == PREC_LEFT_PAREN) // (E) = E
            {
                elem = stack_pop(stack);       // E
                elemBuffer = stack_pop(stack); // (
                free(elemBuffer);              // free (
                elemBuffer = stack_pop(stack); // <
                continue;
            }
            elemBuffer = stack_pop(stack); // E
            // free(elem);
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
                parser_error(p, 2, "Expression syntax error");
                return NULL;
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
                parser_error(p, 2, "Expression syntax error");
                return NULL;
            }

            if (elemBuffer->type == EXPR_NON_TERMINAL)
            {
                elem->node->binaryOp.lNode = elemBuffer->node; // E-
                free(elemBuffer);
            }
            else
            {
                parser_error(p, 2, "Expression syntax error");
                return NULL;
            }

            elemBuffer = stack_pop(stack); // assume <
        }
        else if (elem->next->operator == PREC_LESS && elem->next->type == EXPR_SIGN) // just <i>
        {
            elemBuffer = elem->next;
            // goes to <
        }
    }
    elem->type = EXPR_NON_TERMINAL;
    return elem;
}