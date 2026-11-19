/**
 * @file test_lexer_line_comments.c
 * @brief Tests for line comments
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro radkove // komentare vcetne edge cases."

#include "lexer.h"
#include <assert.h>
#include <stdio.h>

static int test_first_token(const char *input, TokenType expectedType, const char *name)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    Token token = lexer_next_token(&lexer);

    fclose(file);

    if (token.type == expectedType)
    {
        // printf("PASS: %s\n", name);
        return 0;
    }

    printf("FAIL: %s\n", name);
    return 1;
}

static int test_three_tokens(const char *input, TokenType expectedFirst, TokenType expectedSecond,
                             TokenType expectedThird, const char *name)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    Token first = lexer_next_token(&lexer);
    Token second = lexer_next_token(&lexer);
    Token third = lexer_next_token(&lexer);

    fclose(file);

    bool passed = first.type == expectedFirst &&
                second.type == expectedSecond &&
                third.type == expectedThird;

    // AI-assisted code
    // Prompt: "Oprav memory leak v test_three_tokens tak, aby se vsechny tokeny
    // po vyhodnoceni testu uvolnily pomoci token_free()."

    token_free(&first);
    token_free(&second);
    token_free(&third);

    if (passed)
    {
        // printf("PASS: %s\n", name);
        return 0;
    }

    printf("FAIL: %s\n", name);
    return 1;
}

int main(void)
{
    int failed = 0;

    // printf("\n--- Basic line comments ---\n");

    failed += test_first_token("// comment\n", TOKEN_EOF, "simple comment");

    failed += test_first_token("//\n", TOKEN_EOF, "empty comment");

    failed += test_first_token("//// comment\n", TOKEN_EOF, "multiple slashes");

    failed += test_first_token("// abc 123 !@#$%^&*()\n", TOKEN_EOF, "special characters inside comment");

    // printf("\n--- Comment ends at newline ---\n");

    failed += test_three_tokens("1// comment\n2", TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_NUMBER_INT,
                                "comment between two integers");

    failed += test_three_tokens("abc// comment\ndef", TOKEN_IDENTIFIER, TOKEN_EOL, TOKEN_KW_DEF,
                                "comment between identifiers");

    // printf("\n--- Comment content is ignored ---\n");

    failed += test_three_tokens("1// + - * / == != \"hello\"\n2", TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_NUMBER_INT,
                                "tokens inside comment are ignored");

    failed += test_three_tokens("1// /* not block comment */\n2", TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_NUMBER_INT,
                                "block comment markers are ignored");

    // printf("\n--- Comment at EOF ---\n");

    failed += test_first_token("// comment", TOKEN_EOF, "comment ending with EOF");

    // printf("\n--- Division must still work ---\n");

    failed += test_first_token("/", TOKEN_DIVIDE, "single slash");

    failed += test_three_tokens("1/2", TOKEN_NUMBER_INT, TOKEN_DIVIDE, TOKEN_NUMBER_INT, "division between integers");

    // printf("\n");

    if (failed == 0)
    {
        printf("Line comment tests passed\n");
        return 0;
    }

    printf("%d line comment tests failed\n", failed);
    return 1;
}