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