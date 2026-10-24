/**
 * @file test_lexer_arrow.c
 * @brief Tests for arrow
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro TOKEN_ARROW, aby -> bylo jeden token a - zustalo TOKEN_MINUS."

#include "../src/lexer.h"

#include <stdio.h>

static int test_tokens(const char *input, const TokenType *expected, int expectedCount, const char *name)
{
    FILE *file = tmpfile();

    if (file == NULL)
    {
        printf("FAIL: %s - cannot create temporary file\n", name);
        return 1;
    }

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    for (int i = 0; i < expectedCount; i++)
    {
        Token token = lexer_next_token(&lexer);

        if (token.type != expected[i])
        {
            printf("FAIL: %s - token %d has wrong type\n", name, i + 1);
            token_free(&token);
            fclose(file);
            return 1;
        }

        token_free(&token);
    }

    fclose(file);
    return 0;
}

int main(void)
{
    int failed = 0;

    TokenType arrow[] = {TOKEN_ARROW, TOKEN_EOF};
    failed += test_tokens("->", arrow, 2, "arrow");

    TokenType minus[] = {TOKEN_MINUS, TOKEN_EOF};
    failed += test_tokens("-", minus, 2, "minus");

    TokenType arrowAndMinus[] = {TOKEN_ARROW, TOKEN_MINUS, TOKEN_EOF};
    failed += test_tokens("-> -", arrowAndMinus, 3, "arrow and minus");

    TokenType minusAndArrow[] = {TOKEN_MINUS, TOKEN_ARROW, TOKEN_EOF};
    failed += test_tokens("-->", minusAndArrow, 3, "minus and arrow");

    TokenType minusIdentifier[] = {TOKEN_MINUS, TOKEN_IDENTIFIER, TOKEN_EOF};
    failed += test_tokens("-x", minusIdentifier, 3, "minus before identifier");

    if (failed != 0)
    {
        return 1;
    }

    printf("Arrow tests passed\n");
    return 0;
}