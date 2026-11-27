/**
 * @file parser.h
 * @brief Syntactic analysis of statements (recursive descent)
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "lexer.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

// AI-assisted code: Claude Opus 5.5 (Anthropic), 2026-09 (tok, nextTok) (peek2);
// later modified by hand
// Prompt (reconstructed, exact wording not recovered): struktura parseru pro rekurzivni sestup
// nad tokeny z lexeru (aktualni token a jeden token dopredu), pozdeji rozsirena o treti token
// kvuli rozpoznani lambd

typedef struct Parser
{
    Token tok;     // current token
    Token nextTok; // token after current token
    Token peek2;   // token after nextTok for lambdas
    int error;

    Lexer *lexer;
    Token *owned;
    size_t ownedCount;
    size_t ownedCap;
} Parser;

int parser_parse(Lexer *lexer, AstNode **out);

void parser_next(Parser *p);

void parser_error(Parser *p, int code, const char *msg);

void token_fprint(FILE *out, const Token *tok);

AstNode *parser_parse_call(Parser *p);

AstNode *parser_parse_if(Parser *p);

bool parser_at_lambda(const Parser *p);

AstNode *parser_parse_lambda(Parser *p);

#endif