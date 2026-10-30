/**
* @file parser.c
 * @brief Syntactic analysis of statements by recursive descent (expressions are handled by expr_parse)
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

#include "parser.h"

#include <stdlib.h>
#include <string.h>

bool at_word(Parser *p, char *word);
void parser_error(Parser *p, int code, char *msg);
Token fetch(Parser *p);
void keep_token(Parser *p, Token t);
void release_tokens(Parser *p);
void parser_next(Parser *p);
bool accept(Parser *p, TokenType type);
bool expect(Parser *p, TokenType type);
bool at_line_end(Parser *p);
bool expect_line_end(Parser *p);
char *token_type_name(TokenType type);

void token_fprint(FILE *out, Token *tok);

bool at_word(Parser *p, char *word)
{
    return p->tok.type == TOKEN_IDENTIFIER && strcmp(p->tok.value.text, word) == 0;
}

void parser_error(Parser *p, int code, char *msg)
{
    if (p->error == 0)
    {
        p->error = code;
        fprintf(stderr, "radek %u: chyba %i: %s ", p->tok.line, code, msg);
        token_fprint(stderr, &(p->tok));
        fprintf(stderr, "\n");
    }
}


Token fetch(Parser *p)
{
    Token t = lexer_next_token(p->lexer);
    keep_token(p, t);
    if (t.type == TOKEN_ERROR && p->error == 0)
    {
        p->error = 1;
        fprintf(stderr, "radek %u: chyba 1: lexikalni chyba\n", t.line);
    }
    return t;
}

void keep_token(Parser *p, Token t)
{
    if (t.type != TOKEN_IDENTIFIER && t.type != TOKEN_STRING)
    {
        return;
    }
    if (p->ownedCount == p->ownedCap)
    {
        size_t newCap = p->ownedCap == 0 ? 64 : p->ownedCap * 2;
        Token *owned = realloc(p->owned, newCap * sizeof *owned);
        if (owned == NULL)
        {
            parser_error(p, 99, "dosla pamet");
            return;
        }
        p->owned = owned;
        p->ownedCap = newCap;
    }
    p->owned[p->ownedCount] = t;
    p->ownedCount++;
}

void release_tokens(Parser *p)
{
    for (size_t i = 0; i < p->ownedCount; i++)
    {
        token_free(&p->owned[i]);
    }
    free(p->owned);
    p->owned = NULL;
    p->ownedCount = 0;
    p->ownedCap = 0;
}

void parser_next(Parser *p)
{
    p->tok = p->nextTok;
    p->nextTok = p->peek2;
    p->peek2 = fetch(p);
}

bool accept(Parser *p, TokenType type)
{
    if (p->tok.type == type)
    {
        parser_next(p);
        return true;
    }
    return false;
}

bool expect(Parser *p, TokenType type)
{
    if (p->tok.type != type)
    {
        char msg[64];
        snprintf(msg, sizeof msg, "ocekavano %s", token_type_name(type));
        parser_error(p, 2, msg);
        return false;
    }
    parser_next(p);
    return true;
}

bool at_line_end(const Parser *p)
{
    return p->tok.type == TOKEN_EOL || p->tok.type == TOKEN_DEDENT || p->tok.type == TOKEN_EOF;
}

bool expect_line_end(Parser *p)
{
    if (p->tok.type == TOKEN_DEDENT || p->tok.type == TOKEN_EOF)
    {
        return true;
    }
    return expect(p, TOKEN_EOL);
}

const char *token_type_name(TokenType type)
{
    switch (type)
    {
    case TOKEN_IDENTIFIER:
        return "ID";
    case TOKEN_KW_DEF:
        return "def";
    case TOKEN_KW_DO:
        return "do";
    case TOKEN_KW_DOUBLE:
        return "Double";
    case TOKEN_KW_ELSE:
        return "else";
    case TOKEN_KW_IF:
        return "if";
    case TOKEN_KW_IMPORT:
        return "import";
    case TOKEN_KW_INT:
        return "Int";
    case TOKEN_KW_RETURN:
        return "return";
    case TOKEN_KW_STRING:
        return "String";
    case TOKEN_KW_THEN:
        return "then";
    case TOKEN_KW_UNIT:
        return "Unit";
    case TOKEN_KW_VAL:
        return "val";
    case TOKEN_KW_VAR:
        return "var";
    case TOKEN_KW_WHILE:
        return "while";
    case TOKEN_NUMBER_INT:
        return "INT_LIT";
    case TOKEN_NUMBER_DOUBLE:
        return "DOUBLE_LIT";
    case TOKEN_STRING:
        return "STRING_LIT";
    case TOKEN_PLUS:
        return "+";
    case TOKEN_MINUS:
        return "-";
    case TOKEN_STAR:
        return "*";
    case TOKEN_DIVIDE:
        return "/";
    case TOKEN_EQUAL:
        return "==";
    case TOKEN_NOT_EQUAL:
        return "!=";
    case TOKEN_LESS:
        return "<";
    case TOKEN_LESS_EQUAL:
        return "<=";
    case TOKEN_GREATER:
        return ">";
    case TOKEN_GREATER_EQUAL:
        return ">=";
    case TOKEN_ASSIGN:
        return "=";
    case TOKEN_DOT:
        return ".";
    case TOKEN_COLON:
        return ":";
    case TOKEN_SEMICOLON:
        return ";";
    case TOKEN_COMMA:
        return ",";
    case TOKEN_LEFT_PAREN:
        return "(";
    case TOKEN_RIGHT_PAREN:
        return ")";
    case TOKEN_MAIN:
        return "@main";
    case TOKEN_EOL:
        return "EOL";
    case TOKEN_INDENT:
        return "INDENT";
    case TOKEN_DEDENT:
        return "DEDENT";
    case TOKEN_EOF:
        return "EOF";
    case TOKEN_ERROR:
        return "ERROR";
    }
    return "?";
}