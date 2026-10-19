/**
 * @file test_lexer_identifiers.c
 * @brief Tests for lexer identifiers
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code from ChatGPT
// Prompt: "Pojdme na test pro prvni implementaci identifikatoru."

#include "lexer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/*
    creates input for lexer from text
    and returns the first token
*/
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

    // basic identifier
    token = get_token("hello");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "hello") == 0);
    token_free(&token);

    // identifier with numbers
    token = get_token("hello123");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "hello123") == 0);
    token_free(&token);

    // identifier starting with underscore
    token = get_token("_hello");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "_hello") == 0);
    token_free(&token);

    // underscore alone is not valid identifier
    token = get_token("_");
    assert(token.type == TOKEN_ERROR);

    printf("Identifier tests passed\n");

    // AI-assisted code
    // Prompt: "Dej mi edge-case testy pro implementaci identifikatoru."

    // single character
    token = get_token("a");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "a") == 0);
    token_free(&token);

    // uppercase identifier
    token = get_token("ABC");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "ABC") == 0);
    token_free(&token);

    // underscore inside identifier
    token = get_token("hello_world");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "hello_world") == 0);
    token_free(&token);

    // multiple underscores
    token = get_token("__hello__");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "__hello__") == 0);
    token_free(&token);

    // number after underscore
    token = get_token("_123");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "_123") == 0);
    token_free(&token);

    // mixed characters
    token = get_token("AbC_123_test");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "AbC_123_test") == 0);
    token_free(&token);

    // identifier long enough to require realloc
    token = get_token("abcdefghijklmnop123456789");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "abcdefghijklmnop123456789") == 0);
    token_free(&token);

    // identifier followed by another character
    token = get_token("hello+");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "hello") == 0);
    token_free(&token);

    // empty input
    token = get_token("");
    assert(token.type == TOKEN_EOF);

    return 0;
}