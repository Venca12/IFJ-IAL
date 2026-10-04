/**
 * @file lexer.c
 * @brief Lexical analyzer for IFJ26
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

#include "lexer.h"
#include <stdlib.h>

/*
    initializes lexer before reading the first token
    input is the input file with source code
*/
void lexer_init(Lexer *lexer, FILE *input)
{
    lexer->input = input;
    lexer->line = 1;
    lexer->reachedEOF = false;
    lexer->hasError = false;
}

/*
    temporary basic version
    for now it only returns EOF
*/
Token lexer_next_token(Lexer *lexer)
{
    Token token;
    token.type = TOKEN_EOF;
    token.line = lexer->line;

    return token;
}

// frees dynamically allocated token memory
void token_free(Token *token)
{
    if (token->type == TOKEN_IDENTIFIER || token->type == TOKEN_STRING)
    {
        free(token->value.text);
        token->value.text = NULL;
    }
}