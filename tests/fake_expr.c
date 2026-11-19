/**
 * @file fake_expr.c
 * @brief FAKE precedence analysis, only for testing the parser until src/expr.c works
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

// AI-assisted code: Claude Opus 5.5 (Anthropic), 2026-11-19.
// Prompt: "muzes mi dat nejakej program na otestovani abych si na tom mohl vytisknout strom? jestli to teda jde aniz
//          bych tam musel neco silene menit"
//
// Not a precedence analysis. It only checks that operands and binary operators alternate and keeps the text of the
// expression in an AST_EXPR_RAW node, so the tree can be printed with ast_print_tree(). An expression that is a single
// call, if or lambda is returned as that node. Same contract as expr_parse() in expr.h: starts on the first token of
// the expression, stops on the first token that cannot continue it. Must not be linked together with src/expr.c.

#include "ast.h"
#include "parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

AstNode *expr_parse(Parser *p);
char *token_type_name(TokenType type); // defined in parser.c

/**
 * @brief Growing buffer for the text of the expression.
 */
typedef struct
{
    char *text;
    size_t len;
    size_t cap;
} TextBuf;

/**
 * @brief Appends a string to the buffer.
 * @param p   parser, error 99 is reported to it when memory runs out
 * @param buf buffer
 * @param s   string to append
 */
static void buf_add(Parser *p, TextBuf *buf, const char *s)
{
    size_t n = strlen(s);
    if (buf->len + n + 1 > buf->cap)
    {
        size_t cap = (buf->cap == 0 ? 64 : buf->cap * 2) + n;
        char *text = realloc(buf->text, cap);
        if (text == NULL)
        {
            parser_error(p, 99, "dosla pamet");
            return;
        }
        buf->text = text;
        buf->cap = cap;
    }
    memcpy(buf->text + buf->len, s, n + 1);
    buf->len += n;
}

/**
 * @brief Checks whether a token is a binary operator.
 * @param type token type
 * @return true for + - * / < <= > >= == != && ||
 */
static bool is_binary_op(TokenType type)
{
    switch (type)
    {
    case TOKEN_PLUS:
    case TOKEN_MINUS:
    case TOKEN_STAR:
    case TOKEN_DIVIDE:
    case TOKEN_LESS:
    case TOKEN_LESS_EQUAL:
    case TOKEN_GREATER:
    case TOKEN_GREATER_EQUAL:
    case TOKEN_EQUAL:
    case TOKEN_NOT_EQUAL:
    case TOKEN_AND:
    case TOKEN_OR:
        return true;
    default:
        return false;
    }
}

static bool fake_expr(Parser *p, TextBuf *buf, AstNode **single, int *parts);

/**
 * @brief Reads one operand with its unary operators: literal, identifier, call, if, lambda, () or (expression).
 * @param p      parser
 * @param buf    text of the expression
 * @param single [out] the node, when the operand is a call, an if or a lambda
 * @param parts  number of pieces of the expression so far
 * @return false on error (already reported)
 */
static bool fake_operand(Parser *p, TextBuf *buf, AstNode **single, int *parts)
{
    char num[64];
    while (p->tok.type == TOKEN_MINUS || p->tok.type == TOKEN_NOT)
    {
        buf_add(p, buf, token_type_name(p->tok.type));
        (*parts)++;
        parser_next(p);
    }
    (*parts)++;
    switch (p->tok.type)
    {
    case TOKEN_IDENTIFIER:
        if (p->nextTok.type == TOKEN_LEFT_PAREN)
        {
            *single = parser_parse_call(p);
            if (*single == NULL)
                return false;
            buf_add(p, buf, (*single)->call.name);
            buf_add(p, buf, "(…)");
            return true;
        }
        buf_add(p, buf, p->tok.value.text);
        parser_next(p);
        return true;
    case TOKEN_NUMBER_INT:
        snprintf(num, sizeof num, "%lld", p->tok.value.intValue);
        buf_add(p, buf, num);
        parser_next(p);
        return true;
    case TOKEN_NUMBER_DOUBLE:
        snprintf(num, sizeof num, "%g", p->tok.value.doubleValue);
        buf_add(p, buf, num);
        parser_next(p);
        return true;
    case TOKEN_STRING:
        buf_add(p, buf, "\"");
        for (const char *c = p->tok.value.text; *c != '\0'; c++)
        {
            // escape sequences back, so the tree stays on one line
            char one[2] = {*c, '\0'};
            buf_add(p, buf,
                    *c == '\n'   ? "\\n"
                    : *c == '\t' ? "\\t"
                    : *c == '\r' ? "\\r"
                    : *c == '"'  ? "\\\""
                    : *c == '\\' ? "\\\\"
                                 : one);
        }
        buf_add(p, buf, "\"");
        parser_next(p);
        return true;
    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
        buf_add(p, buf, token_type_name(p->tok.type));
        parser_next(p);
        return true;
    case TOKEN_KW_IF:
        *single = parser_parse_if(p);
        buf_add(p, buf, "if(…)");
        return *single != NULL;
    case TOKEN_LEFT_PAREN:
        if (parser_at_lambda(p))
        {
            *single = parser_parse_lambda(p);
            buf_add(p, buf, "lambda(…)");
            return *single != NULL;
        }
        parser_next(p);
        if (p->tok.type == TOKEN_RIGHT_PAREN)
        {
            buf_add(p, buf, "()");
            parser_next(p);
            return true;
        }
        buf_add(p, buf, "(");
        (*parts)++;
        if (!fake_expr(p, buf, single, parts))
            return false;
        if (p->tok.type != TOKEN_RIGHT_PAREN)
        {
            parser_error(p, 2, "ocekavana ) ve vyrazu");
            return false;
        }
        buf_add(p, buf, ")");
        parser_next(p);
        return true;
    default:
        parser_error(p, 2, "ocekavan operand vyrazu");
        return false;
    }
}

/**
 * @brief Reads operand { binary-operator operand }.
 * @param p      parser
 * @param buf    text of the expression
 * @param single [out] the node of the last call, if or lambda operand
 * @param parts  number of pieces of the expression so far
 * @return false on error (already reported)
 */
static bool fake_expr(Parser *p, TextBuf *buf, AstNode **single, int *parts)
{
    if (!fake_operand(p, buf, single, parts))
        return false;
    while (is_binary_op(p->tok.type))
    {
        buf_add(p, buf, " ");
        buf_add(p, buf, token_type_name(p->tok.type));
        buf_add(p, buf, " ");
        (*parts)++;
        parser_next(p);
        if (!fake_operand(p, buf, single, parts))
            return false;
    }
    return true;
}

AstNode *expr_parse(Parser *p)
{
    int line = (int)p->tok.line;
    TextBuf buf = {NULL, 0, 0};
    AstNode *single = NULL;
    int parts = 0;
    AstNode *result = NULL;

    if (fake_expr(p, &buf, &single, &parts) && p->error == 0)
    {
        // a lone call, if or lambda stays a real node, everything else becomes [text]
        result = (parts == 1 && single != NULL) ? single : ast_expr_raw(buf.text, line);
    }
    free(buf.text);
    return result;
}
