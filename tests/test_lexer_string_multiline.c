/**
 * @file test_lexer_string_multiline.c
 * @brief Tests for multiline String literals
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro viceradkove String literaly vcetne edge cases."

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

    // printf("\n--- Basic multiline String literals ---\n");

    failed += test_string("\"\"\"\"\"\"", "", "empty multiline String");
    failed += test_string("\"\"\"hello\"\"\"", "hello", "simple multiline String");
    failed += test_string("\"\"\"123 abc\"\"\"", "123 abc", "text content");

    // printf("\n--- Real newlines ---\n");

    failed += test_string("\"\"\"hello\nworld\"\"\"", "hello\nworld", "one newline");

    failed += test_string("\"\"\"A\nB\nC\"\"\"", "A\nB\nC", "multiple newlines");

    failed += test_string("\"\"\"\nhello\n\"\"\"", "\nhello\n", "newlines around text");

    // printf("\n--- Escape sequences are literal ---\n");

    failed += test_string("\"\"\"\\n\"\"\"", "\\n", "literal backslash n");

    failed += test_string("\"\"\"\\t\"\"\"", "\\t", "literal backslash t");

    failed += test_string("\"\"\"\\r\"\"\"", "\\r", "literal backslash r");

    failed += test_string("\"\"\"hello\\nworld\"\"\"", "hello\\nworld", "escape is not evaluated");

    // printf("\n--- Quotes inside multiline String ---\n");

    failed += test_string("\"\"\"a\"b\"\"\"", "a\"b", "single quote inside");

    failed += test_string("\"\"\"a\"\"b\"\"\"", "a\"\"b", "two quotes inside");

    failed += test_string("\"\"\"abc\\\"\"\"", "abc\\", "backslash before closing quotes");

    // printf("\n--- Unterminated multiline String ---\n");

    failed += test_error("\"\"\"", "opening delimiter only");
    failed += test_error("\"\"\"abc", "missing closing delimiter");
    failed += test_error("\"\"\"abc\"", "only one closing quote");
    failed += test_error("\"\"\"abc\"\"", "only two closing quotes");

    // printf("\n--- Following token must not be consumed ---\n");

    failed += test_string_then_token("\"\"\"abc\"\"\"+", "abc", TOKEN_PLUS, "multiline String +");

    failed += test_string_then_token("\"\"\"abc\"\"\")", "abc", TOKEN_RIGHT_PAREN, "multiline String )");

    failed += test_string_then_token("\"\"\"a\nb\"\"\";", "a\nb", TOKEN_SEMICOLON, "multiline String ;");

    // printf("\n");

    if (failed == 0)
    {
        printf("Multiline String tests passed\n");
        return 0;
    }

    printf("%d multiline String tests failed\n", failed);
    return 1;
}