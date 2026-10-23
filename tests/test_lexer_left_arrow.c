/**
 * @file test_lexer_left_arrow.c
 * @brief Tests for left arrow operator
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro operator <- jako TOKEN_LEFT_ARROW."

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

    token = get_token("<-");
    assert(token.type == TOKEN_LEFT_ARROW);

    token = get_token("<");
    assert(token.type == TOKEN_LESS);

    token = get_token("<=");
    assert(token.type == TOKEN_LESS_EQUAL);

    printf("Left arrow tests passed\n");

    return 0;
}