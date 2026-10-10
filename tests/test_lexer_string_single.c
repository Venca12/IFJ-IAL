/**
 * @file test_lexer_string.c
 * @brief Tests for single-line String literals
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor kompletni testy pro jednoradkove String literaly,
// podporovane escape sekvence a chybove stavy."

#include "lexer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int test_string(const char *input, const char *expectedValue, const char *name)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    Token token = lexer_next_token(&lexer);
    Token nextToken = lexer_next_token(&lexer);

    int result = 1;

    if (token.type == TOKEN_STRING && token.value.text != NULL && strcmp(token.value.text, expectedValue) == 0 &&
        nextToken.type == TOKEN_EOF)
    {
        // printf("PASS: %s\n", name);
        result = 0;
    }
    else
    {
        printf("FAIL: %s\n", name);
    }

    token_free(&token);
    fclose(file);

    return result;
}

static int test_error(const char *input, const char *name)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    Token token = lexer_next_token(&lexer);

    if (token.type == TOKEN_ERROR)
    {
        // printf("PASS: %s\n", name);
        fclose(file);
        return 0;
    }

    printf("FAIL: %s\n", name);

    token_free(&token);
    fclose(file);

    return 1;
}

static int test_string_then_token(const char *input, const char *expectedValue, TokenType expectedSecond,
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

    int result = 1;

    if (first.type == TOKEN_STRING && first.value.text != NULL && strcmp(first.value.text, expectedValue) == 0 &&
        second.type == expectedSecond)
    {
        // printf("PASS: %s\n", name);
        result = 0;
    }
    else
    {
        printf("FAIL: %s\n", name);
    }

    token_free(&first);
    token_free(&second);
    fclose(file);

    return result;
}

int main(void)
{
    int failed = 0;

    // printf("\n--- Basic String literals ---\n");

    failed += test_string("\"\"", "", "empty string");
    failed += test_string("\"a\"", "a", "\"a\"");
    failed += test_string("\"hello\"", "hello", "\"hello\"");
    failed += test_string("\"Hello world\"", "Hello world", "\"Hello world\"");
    failed += test_string("\"123456\"", "123456", "\"123456\"");
    failed += test_string("\"abc 123 !?\"", "abc 123 !?", "mixed characters");

    // printf("\n--- Supported escape sequences ---\n");

    failed += test_string("\"\\\\\"", "\\", "\\\\");
    failed += test_string("\"\\\"\"", "\"", "\\\"");
    failed += test_string("\"\\n\"", "\n", "\\n");
    failed += test_string("\"\\r\"", "\r", "\\r");
    failed += test_string("\"\\t\"", "\t", "\\t");

    // printf("\n--- Combined escape sequences ---\n");

    failed += test_string("\"hello\\nworld\"", "hello\nworld", "newline escape");
    failed += test_string("\"a\\tb\"", "a\tb", "tab escape");
    failed += test_string("\"a\\rb\"", "a\rb", "carriage return escape");
    failed += test_string("\"a\\\\b\"", "a\\b", "backslash in text");
    failed += test_string("\"say \\\"hello\\\"\"", "say \"hello\"", "escaped quotes");
    failed += test_string("\"a\\\\b\\\"c\\nd\\re\\tf\"", "a\\b\"c\nd\re\tf", "all escapes combined");

    // printf("\n--- Invalid escape sequences ---\n");

    failed += test_error("\"\\a\"", "\\a");
    failed += test_error("\"\\b\"", "\\b");
    failed += test_error("\"\\0\"", "\\0");
    failed += test_error("\"\\x\"", "\\x");
    failed += test_error("\"\\1\"", "\\1");
    failed += test_error("\"\\?\"", "\\?");
    failed += test_error("\"\\'\"", "\\'");

    // printf("\n--- Unterminated String literals ---\n");

    failed += test_error("\"", "opening quote only");
    failed += test_error("\"abc", "missing closing quote");
    failed += test_error("\"abc\\", "unfinished escape at EOF");

    // printf("\n--- Real newline is forbidden ---\n");

    failed += test_error("\"abc\nxyz\"", "LF inside String");
    failed += test_error("\"abc\rxyz\"", "CR inside String");

    // printf("\n--- Following token must not be consumed ---\n");

    failed += test_string_then_token("\"abc\"+", "abc", TOKEN_PLUS, "\"abc\" +");
    failed += test_string_then_token("\"abc\"-", "abc", TOKEN_MINUS, "\"abc\" -");
    failed += test_string_then_token("\"abc\"*", "abc", TOKEN_STAR, "\"abc\" *");
    failed += test_string_then_token("\"abc\"/", "abc", TOKEN_DIVIDE, "\"abc\" /");
    failed += test_string_then_token("\"abc\")", "abc", TOKEN_RIGHT_PAREN, "\"abc\" )");
    failed += test_string_then_token("\"abc\";", "abc", TOKEN_SEMICOLON, "\"abc\" ;");

    // printf("\n");

    if (failed == 0)
    {
        printf("Single line String tests passed\n");
        return 0;
    }

    printf("%d Single line String tests failed\n", failed);
    return 1;
}