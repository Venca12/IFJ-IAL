/**
 * @file test_lexer_double.c
 * @brief Tests for Double literals
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vygeneruj kompletni test_lexer_double.c pro Double literaly podle
// specifikace IFJ26, vcetne edge cases a vypisu kazdeho PASS/FAIL testu."

#include "lexer.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static bool double_equal(double first, double second)
{
    double difference = first - second;

    if (difference < 0.0)
    {
        difference = -difference;
    }

    double scale = first;

    if (scale < 0.0)
    {
        scale = -scale;
    }

    if (scale < 1.0)
    {
        scale = 1.0;
    }

    return difference < 1e-12 * scale;
}

static int test_double(const char *input, double expectedValue, const char *name)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    Token token = lexer_next_token(&lexer);
    Token nextToken = lexer_next_token(&lexer);

    fclose(file);

    if (token.type == TOKEN_NUMBER_DOUBLE && double_equal(token.value.doubleValue, expectedValue) &&
        nextToken.type == TOKEN_EOF)
    {
        // printf("PASS: %s\n", name);
        return 0;
    }

    printf("FAIL: %s\n", name);
    return 1;
}

// AI-assisted code
// Prompt: "Pridej test, ktery overi, ze Double literal je preveden presne stejne
// jako standardni funkce strtod(), vcetne porovnani vysledne double hodnoty."

static int test_double_exact(const char *input, const char *name)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    Token token = lexer_next_token(&lexer);
    double expectedValue = strtod(input, NULL);

    fclose(file);

    if (token.type == TOKEN_NUMBER_DOUBLE &&
        token.value.doubleValue == expectedValue)
    {
        return 0;
    }

    printf("FAIL: %s\n", name);
    return 1;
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

    fclose(file);

    if (token.type == TOKEN_ERROR)
    {
        // printf("PASS: %s\n", name);
        return 0;
    }

    printf("FAIL: %s\n", name);
    return 1;
}

static int test_token(const char *input, TokenType expectedType, const char *name)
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

static int test_double_then_token(const char *input, double expectedValue, TokenType expectedSecond, const char *name)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    Token first = lexer_next_token(&lexer);
    Token second = lexer_next_token(&lexer);

    fclose(file);

    if (first.type == TOKEN_NUMBER_DOUBLE && double_equal(first.value.doubleValue, expectedValue) &&
        second.type == expectedSecond)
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

    // printf("\n--- Basic decimal literals ---\n");

    failed += test_double("0.0", 0.0, "0.0");
    failed += test_double("0.5", 0.5, "0.5");
    failed += test_double("1.0", 1.0, "1.0");
    failed += test_double("1.5", 1.5, "1.5");
    failed += test_double("12.34", 12.34, "12.34");
    failed += test_double("123.456", 123.456, "123.456");
    failed += test_double_exact("3.14159", "3.14159 exact strtod value");

    // printf("\n--- Missing integer part ---\n");

    failed += test_double(".0", 0.0, ".0");
    failed += test_double(".5", 0.5, ".5");
    failed += test_double(".123", 0.123, ".123");
    failed += test_double(".999", 0.999, ".999");

    // printf("\n--- Underscores ---\n");

    failed += test_double("1_2.34", 12.34, "1_2.34");
    failed += test_double("12.3_4", 12.34, "12.3_4");
    failed += test_double("1_2.3_4", 12.34, "1_2.3_4");
    failed += test_double(".1_2_3", 0.123, ".1_2_3");
    failed += test_double("1_234.5_678", 1234.5678, "1_234.5_678");

    // printf("\n--- Exponent without decimal point ---\n");

    failed += test_double("1e0", 1.0, "1e0");
    failed += test_double("1e1", 10.0, "1e1");
    failed += test_double("1e3", 1000.0, "1e3");
    failed += test_double("1E3", 1000.0, "1E3");
    failed += test_double("12e2", 1200.0, "12e2");

    // printf("\n--- Exponent sign ---\n");

    failed += test_double("1e+3", 1000.0, "1e+3");
    failed += test_double("1e-1", 0.1, "1e-1");
    failed += test_double("1e-3", 0.001, "1e-3");
    failed += test_double("12E+2", 1200.0, "12E+2");
    failed += test_double("12E-2", 0.12, "12E-2");

    // printf("\n--- Decimal with exponent ---\n");

    failed += test_double("1.2e3", 1200.0, "1.2e3");
    failed += test_double("1.2E3", 1200.0, "1.2E3");
    failed += test_double("1.2e+3", 1200.0, "1.2e+3");
    failed += test_double("1.2e-3", 0.0012, "1.2e-3");
    failed += test_double(".5e2", 50.0, ".5e2");
    failed += test_double(".5E-2", 0.005, ".5E-2");
    failed += test_double("12.5e1", 125.0, "12.5e1");

    // printf("\n--- Underscores in exponent ---\n");

    failed += test_double("1e1_0", 1e10, "1e1_0");
    failed += test_double("1E1_0", 1e10, "1E1_0");
    failed += test_double("1.2e1_0", 1.2e10, "1.2e1_0");
    failed += test_double("1_2.5e1_0", 1.25e11, "1_2.5e1_0");

    // printf("\n--- d / D suffix ---\n");

    failed += test_double("1.5d", 1.5, "1.5d");
    failed += test_double("1.5D", 1.5, "1.5D");
    failed += test_double(".5d", 0.5, ".5d");
    failed += test_double(".5D", 0.5, ".5D");
    failed += test_double("1e2d", 100.0, "1e2d");
    failed += test_double("1e2D", 100.0, "1e2D");
    failed += test_double("1.2e3d", 1200.0, "1.2e3d");
    failed += test_double("1.2e3D", 1200.0, "1.2e3D");
    failed += test_double("1_2.3_4e2D", 1234.0, "1_2.3_4e2D");

    // printf("\n--- Missing fractional digits ---\n");

    failed += test_error("1.", "1.");
    failed += test_error("12.", "12.");
    failed += test_error("0.", "0.");
    failed += test_error("1._2", "1._2");

    // printf("\n--- Invalid underscores in decimal part ---\n");

    failed += test_error("1_.2", "1_.2");
    failed += test_error("1.2_", "1.2_");
    failed += test_error("1.2__3", "1.2__3");
    failed += test_error(".5_", ".5_");
    failed += test_error(".5__2", ".5__2");
    failed += test_error("1_2_.3", "1_2_.3");

    // printf("\n--- Missing exponent digits ---\n");

    failed += test_error("1e", "1e");
    failed += test_error("1E", "1E");
    failed += test_error("1e+", "1e+");
    failed += test_error("1e-", "1e-");
    failed += test_error("1.2e", "1.2e");
    failed += test_error("1.2E", "1.2E");
    failed += test_error("1.2e+", "1.2e+");
    failed += test_error("1.2e-", "1.2e-");
    failed += test_error(".5e", ".5e");
    failed += test_error(".5e+", ".5e+");
    failed += test_error(".5e-", ".5e-");

    // printf("\n--- Invalid underscores in exponent ---\n");

    failed += test_error("1e_2", "1e_2");
    failed += test_error("1e+_2", "1e+_2");
    failed += test_error("1e-_2", "1e-_2");
    failed += test_error("1e2_", "1e2_");
    failed += test_error("1e1__0", "1e1__0");
    failed += test_error("1.2e_3", "1.2e_3");
    failed += test_error("1.2e3_", "1.2e3_");
    failed += test_error("1.2e3__4", "1.2e3__4");

    // printf("\n--- Unsupported f / F suffix ---\n");

    failed += test_error("1.5f", "1.5f");
    failed += test_error("1.5F", "1.5F");
    failed += test_error(".5f", ".5f");
    failed += test_error(".5F", ".5F");
    failed += test_error("1e2f", "1e2f");
    failed += test_error("1e2F", "1e2F");
    failed += test_error("1.2e3f", "1.2e3f");
    failed += test_error("1.2e3F", "1.2e3F");

    // printf("\n--- Following token must not be consumed ---\n");

    failed += test_double_then_token("1.5+", 1.5, TOKEN_PLUS, "1.5 +");
    failed += test_double_then_token("1.5-", 1.5, TOKEN_MINUS, "1.5 -");
    failed += test_double_then_token("1.5*", 1.5, TOKEN_STAR, "1.5 *");
    failed += test_double_then_token("1.5/", 1.5, TOKEN_DIVIDE, "1.5 /");
    failed += test_double_then_token(".5)", 0.5, TOKEN_RIGHT_PAREN, ".5 )");
    failed += test_double_then_token("1e2;", 100.0, TOKEN_SEMICOLON, "1e2 ;");
    failed += test_double_then_token("1.5d+", 1.5, TOKEN_PLUS, "1.5d +");
    failed += test_double_then_token("1.5D)", 1.5, TOKEN_RIGHT_PAREN, "1.5D )");
    failed += test_double_then_token("1.2e-3*", 0.0012, TOKEN_STAR, "1.2e-3 *");

    // printf("\n--- Int and dot must stay separate token types ---\n");

    failed += test_token("0", TOKEN_NUMBER_INT, "0 is Int");
    failed += test_token("1", TOKEN_NUMBER_INT, "1 is Int");
    failed += test_token("123", TOKEN_NUMBER_INT, "123 is Int");
    failed += test_token(".", TOKEN_DOT, ". is DOT");

    // printf("\n");

    if (failed == 0)
    {
        printf("Double tests passed\n");
        return 0;
    }

    printf("%d Double tests failed\n", failed);
    return 1;
}