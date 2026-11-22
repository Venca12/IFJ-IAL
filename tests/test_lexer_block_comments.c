/**
 * @file test_lexer_block_comments.c
 * @brief Tests for block comments
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro blokove komentare vcetne vnoreni a novych radku."

#include "lexer.h"
#include <assert.h>
#include <stdio.h>

static int test_first_token(const char *input, TokenType expected, const char *name)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    Token token = lexer_next_token(&lexer);

    int failed = token.type != expected;

    if (failed)
    {
        printf("FAIL: %s\n", name);
    }

    token_free(&token);
    fclose(file);

    return failed;
}

static int test_three_tokens(const char *input, TokenType firstType, TokenType secondType, TokenType thirdType,
                             const char *name)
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

    int failed = first.type != firstType || second.type != secondType || third.type != thirdType;

    if (failed)
    {
        printf("FAIL: %s\n", name);
    }

    token_free(&first);
    token_free(&second);
    token_free(&third);

    fclose(file);

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += test_first_token("/* comment */123", TOKEN_NUMBER_INT, "simple block comment");

    // AI-assisted code
    // Prompt: "Pridej test, ktery overi, ze blokovy komentar na zacatku radku
    // nezpusobi odsazeni a nasledujici token se nacte normalne."

    failed += test_first_token("/* c */ import ifj26.*", TOKEN_KW_IMPORT,
                            "block comment before first token");

    failed += test_three_tokens("1/* comment */2", TOKEN_NUMBER_INT, TOKEN_NUMBER_INT, TOKEN_EOF,
                                "comment separates integers");

    failed += test_first_token("/* outer /* inner */ outer */123", TOKEN_NUMBER_INT, "nested block comment");

    failed += test_first_token("/* a /* b /* c */ b */ a */123", TOKEN_NUMBER_INT, "deep nested block comment");

    failed += test_first_token("/* unterminated", TOKEN_ERROR, "unterminated block comment");

    failed += test_first_token("/* outer /* inner */", TOKEN_ERROR, "unterminated outer comment");

    failed += test_three_tokens("1/* first\nsecond */\n2", TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_NUMBER_INT,
                                "multiline block comment");

    failed += test_three_tokens("1/* first\nsecond */   \n2", TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_NUMBER_INT,
                                "whitespace after multiline comment");

    failed += test_three_tokens("1/* first\nsecond */+2", TOKEN_NUMBER_INT, TOKEN_ERROR, TOKEN_ERROR,
                                "token after multiline comment");

    failed += test_first_token("/", TOKEN_DIVIDE, "division still works");

    if (failed == 0)
    {
        printf("Block comment tests passed\n");
        return 0;
    }

    printf("%d block comment tests failed\n", failed);
    return 1;
}