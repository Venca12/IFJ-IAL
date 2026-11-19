/**
 * @file fake_expr.c
 * @brief FAKE expression parser (precedence climbing), only for testing until src/expr.c works
 * Project: Compiler IFJ26
 *
 * @author David Vencalek (xvencad00)
 */

// AI-assisted code: Claude Opus 5.5 (Anthropic), 2026-11-19.
// Prompt: "muzes mi dat nejakej program na otestovani abych si na tom mohl vytisknout strom?" and later
//         "no ale generaci te sesmantiky" (the semantic checks need real expression trees, not token text).
//
// NOT a precedence analysis – the assignment requires the precedence table method for the final submission, this file
// must never replace src/expr.c there. It parses expressions by precedence climbing and builds the same nodes the real
// analysis is meant to build (AST_BINARY, AST_UNARY, leaves, calls), so that the semantic analysis can be tested.
// Same contract as expr_parse() in expr.h: starts on the first token of the expression, stops on the first token
// that cannot continue it. Must not be linked together with src/expr.c.

#include "ast.h"
#include "parser.h"

#include <stdbool.h>

AstNode *expr_parse(Parser *p);

/**
 * @brief Binding power of a binary operator token, -1 for a token that is not a binary operator.
 *
 * From the lowest: || (0), && (1), == != (2), < <= > >= (3), + - (4), * / (5). Unary - and ! bind tighter than all.
 * @param type token type
 * @return binding power, or -1
 */
static int binary_power(TokenType type)
{
    switch (type)
    {
    case TOKEN_OR:
        return 0;
    case TOKEN_AND:
        return 1;
    case TOKEN_EQUAL:
    case TOKEN_NOT_EQUAL:
        return 2;
    case TOKEN_LESS:
    case TOKEN_LESS_EQUAL:
    case TOKEN_GREATER:
    case TOKEN_GREATER_EQUAL:
        return 3;
    case TOKEN_PLUS:
    case TOKEN_MINUS:
        return 4;
    case TOKEN_STAR:
    case TOKEN_DIVIDE:
        return 5;
    default:
        return -1;
    }
}

/**
 * @brief Maps a binary operator token to the operator stored in AST_BINARY.
 * @param type token type, binary_power(type) >= 0
 * @return the operator
 */
static PrecOp binary_operator(TokenType type)
{
    switch (type)
    {
    case TOKEN_OR:
        return PREC_OR;
    case TOKEN_AND:
        return PREC_AND;
    case TOKEN_EQUAL:
        return PREC_EQUAL;
    case TOKEN_NOT_EQUAL:
        return PREC_NOT_EQUAL;
    case TOKEN_LESS:
        return PREC_LESS;
    case TOKEN_LESS_EQUAL:
        return PREC_LESS_EQUAL;
    case TOKEN_GREATER:
        return PREC_GREATER;
    case TOKEN_GREATER_EQUAL:
        return PREC_GREATER_EQUAL;
    case TOKEN_PLUS:
        return PREC_PLUS;
    case TOKEN_MINUS:
        return PREC_MINUS;
    case TOKEN_STAR:
        return PREC_STAR;
    default:
        return PREC_DIVIDE;
    }
}

static AstNode *parse_binary(Parser *p, int minPower);

/**
 * @brief Parses an operand: literal, identifier, call, if, lambda, () or a parenthesised expression.
 * @param p parser
 * @return the node, NULL on error (already reported)
 */
static AstNode *parse_primary(Parser *p)
{
    int line = (int)p->tok.line;
    AstNode *node = NULL;
    switch (p->tok.type)
    {
    case TOKEN_IDENTIFIER:
        if (p->nextTok.type == TOKEN_LEFT_PAREN)
            return parser_parse_call(p);
        node = ast_id(p->tok.value.text, line);
        break;
    case TOKEN_NUMBER_INT:
        node = ast_int_lit(p->tok.value.intValue, line);
        break;
    case TOKEN_NUMBER_DOUBLE:
        node = ast_double_lit(p->tok.value.doubleValue, line);
        break;
    case TOKEN_STRING:
        node = ast_string_lit(p->tok.value.text, line);
        break;
    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
        node = ast_bool_lit(p->tok.type == TOKEN_KW_TRUE, line);
        break;
    case TOKEN_KW_IF:
        return parser_parse_if(p);
    case TOKEN_LEFT_PAREN:
        if (parser_at_lambda(p))
            return parser_parse_lambda(p);
        parser_next(p);
        if (p->tok.type == TOKEN_RIGHT_PAREN)
        {
            parser_next(p);
            return ast_unit_lit(line);
        }
        node = parse_binary(p, 0);
        if (node == NULL)
            return NULL;
        if (p->tok.type != TOKEN_RIGHT_PAREN)
        {
            parser_error(p, 2, "ocekavana ) ve vyrazu");
            return NULL;
        }
        break;
    default:
        parser_error(p, 2, "ocekavan operand vyrazu");
        return NULL;
    }
    parser_next(p); // the last token of the operand (the literal, the identifier or ')')
    return node;
}

/**
 * @brief Parses prefix unary operators (- and !) followed by an operand. A minus before a number literal becomes
 * part of the literal, as ast.h describes.
 * @param p parser
 * @return the node, NULL on error (already reported)
 */
static AstNode *parse_unary(Parser *p)
{
    int line = (int)p->tok.line;
    if (p->tok.type == TOKEN_MINUS || p->tok.type == TOKEN_NOT)
    {
        bool isMinus = p->tok.type == TOKEN_MINUS;
        parser_next(p);
        AstNode *operand = parse_unary(p);
        if (operand == NULL)
            return NULL;
        if (isMinus && operand->kind == AST_INT_LIT)
        {
            operand->intLit.value = -operand->intLit.value;
            return operand;
        }
        if (isMinus && operand->kind == AST_DOUBLE_LIT)
        {
            operand->doubleLit.value = -operand->doubleLit.value;
            return operand;
        }
        return ast_unary(isMinus ? PREC_MINUS : PREC_NOT, operand, line);
    }
    return parse_primary(p);
}

/**
 * @brief Parses operand { operator operand } for operators with binding power at least @p minPower.
 *
 * Left associative; relational and equality operators are non-associative (a < b < c is error 2).
 * @param p        parser
 * @param minPower lowest binding power accepted at this level
 * @return the node, NULL on error (already reported)
 */
static AstNode *parse_binary(Parser *p, int minPower)
{
    AstNode *left = parse_unary(p);
    while (left != NULL && binary_power(p->tok.type) >= minPower)
    {
        int line = (int)p->tok.line;
        TokenType op = p->tok.type;
        int power = binary_power(op);
        parser_next(p);
        AstNode *right = parse_binary(p, power + 1);
        if (right == NULL)
            return NULL;
        left = ast_binary(binary_operator(op), left, right, line);
        if ((power == 2 || power == 3) && binary_power(p->tok.type) == power)
        {
            parser_error(p, 2, "retezeni relacnich operatoru neni povoleno");
            return NULL;
        }
    }
    return left;
}

AstNode *expr_parse(Parser *p)
{
    return parse_binary(p, 0);
}
