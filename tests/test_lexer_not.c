/**
 * @file test_lexer_not.c
 * @brief Tests for NOT operator
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor test pro TOKEN_NOT a over, ze != stale funguje."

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

    token = get_token("!");
    assert(token.type == TOKEN_NOT);

    token = get_token("!=");
    assert(token.type == TOKEN_NOT_EQUAL);

    printf("Not operator tests passed\n");

    return 0;
}