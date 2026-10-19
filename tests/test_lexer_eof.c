/**
 * @file test_lexer_eof.c
 * @brief Tests for EOF handling
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy korektniho dokonceni posledniho tokenu, DEDENT pred EOF a stabilniho TOKEN_EOF"

#include "lexer.h"
#include <assert.h>
#include <stdio.h>

static int test_tokens(const char *input, const TokenType *expected, int expectedCount, const char *name)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    for (int i = 0; i < expectedCount; i++)
    {
        Token token = lexer_next_token(&lexer);

        if (token.type != expected[i])
        {
            printf("FAIL: %s\n", name);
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

    TokenType empty[] = {TOKEN_EOF};
    failed += test_tokens("", empty, 1, "empty input");

    TokenType identifier[] = {TOKEN_IDENTIFIER, TOKEN_EOF};

    failed += test_tokens("abc", identifier, 2, "identifier ends at EOF");

    TokenType integer[] = {TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("123", integer, 2, "integer ends at EOF");

    TokenType string[] = {TOKEN_STRING, TOKEN_EOF};

    failed += test_tokens("\"abc\"", string, 2, "String ends at EOF");

    TokenType noFinalEol[] = {TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("1", noFinalEol, 2, "no EOL required before EOF");

    TokenType finalEol[] = {TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_EOF};

    failed += test_tokens("1\n", finalEol, 3, "physical newline before EOF");

    TokenType indentation[] = {TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_INDENT, TOKEN_NUMBER_INT, TOKEN_DEDENT, TOKEN_EOF};

    failed += test_tokens("1\n  2", indentation, 6, "DEDENT before EOF");

    TokenType nestedIndentation[] = {TOKEN_NUMBER_INT, TOKEN_EOL,        TOKEN_INDENT, TOKEN_NUMBER_INT, TOKEN_EOL,
                                     TOKEN_INDENT,     TOKEN_NUMBER_INT, TOKEN_DEDENT, TOKEN_DEDENT,     TOKEN_EOF};

    failed += test_tokens("1\n  2\n    3", nestedIndentation, 10, "multiple DEDENT tokens before EOF");

    TokenType trailingWhitespace[] = {TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("1   ", trailingWhitespace, 2, "whitespace before EOF");

    TokenType commentOnly[] = {TOKEN_EOF};

    failed += test_tokens("// comment", commentOnly, 1, "line comment ends at EOF");

    TokenType commentInIndent[] = {TOKEN_NUMBER_INT, TOKEN_EOL,    TOKEN_INDENT,
                                   TOKEN_NUMBER_INT, TOKEN_DEDENT, TOKEN_EOF};

    failed += test_tokens("1\n  2 // comment", commentInIndent, 6, "line comment does not skip DEDENT before EOF");

    if (failed == 0)
    {
        printf("EOF tests passed\n");
        return 0;
    }

    printf("%d EOF tests failed\n", failed);
    return 1;
}