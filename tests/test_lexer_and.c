/**
 * @file test_lexer_and.c
 * @brief Tests for AND operator
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro operator && jako TOKEN_AND."

#include "lexer.h"
#include <assert.h>
#include <stdio.h>

static Token get_token(const char *input)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    Token token = lexer_next_token(&lexer);

    fclose(file);

    return token;
}

int main(void)
{
    Token token;

    token = get_token("&&");
    assert(token.type == TOKEN_AND);

    token = get_token("&");
    assert(token.type == TOKEN_ERROR);

    token = get_token("&a");
    assert(token.type == TOKEN_ERROR);

    printf("And operator tests passed\n");

    return 0;
}