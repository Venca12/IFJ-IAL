/**
 * @file test_lexer_errors.c
 * @brief Tests for lexical errors
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy lexikalnich chyb lexeru"

#include "lexer.h"
#include <assert.h>
#include <stdio.h>

static int test_error(const char *input, const char *name)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    Token token;

    do
    {
        token = lexer_next_token(&lexer);

        if (token.type == TOKEN_ERROR)
        {
            token_free(&token);
            fclose(file);
            // printf("PASS: %s\n", name);
            return 0;
        }

        token_free(&token);

    } while (token.type != TOKEN_EOF);

    fclose(file);

    printf("FAIL: %s\n", name);
    return 1;
}

int main(void)
{
    int failed = 0;

    failed += test_error("_", "underscore alone");

    failed += test_error("01", "leading zero");
    failed += test_error("1_", "underscore after Int");
    failed += test_error("1__2", "double underscore in Int");

    failed += test_error("1L", "unsupported Int suffix L");
    failed += test_error("1f", "unsupported numeric suffix f");

    failed += test_error("0x10", "hexadecimal literal");
    failed += test_error("0b10", "binary literal");
    failed += test_error("0o10", "octal literal");

    failed += test_error("1.", "missing fractional digit");
    failed += test_error("1e", "missing exponent");
    failed += test_error("1e+", "missing exponent digit");
    failed += test_error("1e_", "invalid exponent underscore");
    failed += test_error("1.0f", "unsupported Double suffix f");
    failed += test_error("1e309", "Double out of range");

    failed += test_error("\"abc", "unterminated String");
    failed += test_error("\"abc\n", "newline inside String");
    failed += test_error("\"\\x\"", "invalid String escape");

    failed += test_error("\"\"\"abc", "unterminated multiline String");

    failed += test_error("/* comment", "unterminated block comment");
    failed += test_error("/* outer /* inner */", "unterminated nested block comment");

    failed += test_error("$", "unknown character");
    failed += test_error("!", "invalid exclamation mark");
    failed += test_error("@foo", "invalid annotation");

    failed += test_error("1\n\t2", "tab in indentation");
    failed += test_error("\t// comment", "tab before comment");

    failed += test_error("1\n    2\n  3", "invalid dedent");

    failed += test_error("(1\n+2)", "invalid continuation indentation");

    if (failed == 0)
    {
        printf("Lexical error tests passed\n");
        return 0;
    }

    printf("%d lexical error tests failed\n", failed);
    return 1;
}