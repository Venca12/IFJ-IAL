/**
 * @file test_lexer_int.c
 * @brief Tests for integer literals
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Dej mi zakladni testy pro int literaly"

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

    // zero
    token = get_token("0");
    assert(token.type == TOKEN_NUMBER_INT);
    assert(token.value.intValue == 0);

    // single digit
    token = get_token("5");
    assert(token.type == TOKEN_NUMBER_INT);
    assert(token.value.intValue == 5);

    // multiple digits
    token = get_token("123");
    assert(token.type == TOKEN_NUMBER_INT);
    assert(token.value.intValue == 123);

    // underscores between digits
    token = get_token("1_000_000");
    assert(token.type == TOKEN_NUMBER_INT);
    assert(token.value.intValue == 1000000);

    // leading zero
    token = get_token("01");
    assert(token.type == TOKEN_ERROR);

    // underscore at the end
    token = get_token("1_");
    assert(token.type == TOKEN_ERROR);

    // two underscores
    token = get_token("1__2");
    assert(token.type == TOKEN_ERROR);

    // zero followed by underscore
    token = get_token("0_1");
    assert(token.type == TOKEN_ERROR);

    // Prompt: "Dej mi testy pro nepodporovane suffixy u int literalu"

    // unsupported numeric suffixes after zero
    token = get_token("0L");
    assert(token.type == TOKEN_ERROR);

    token = get_token("0l");
    assert(token.type == TOKEN_ERROR);

    token = get_token("0f");
    assert(token.type == TOKEN_ERROR);

    token = get_token("0F");
    assert(token.type == TOKEN_ERROR);

    // unsupported numeric suffixes after non-zero integer
    token = get_token("12L");
    assert(token.type == TOKEN_ERROR);

    token = get_token("12l");
    assert(token.type == TOKEN_ERROR);

    token = get_token("12f");
    assert(token.type == TOKEN_ERROR);

    token = get_token("12F");
    assert(token.type == TOKEN_ERROR);

    // Prompt: "Dej mi edge case testy pro int literaly"

    // number followed by operator
    token = get_token("123+");
    assert(token.type == TOKEN_NUMBER_INT);
    assert(token.value.intValue == 123);

    // number followed by identifier start
    token = get_token("42abc");
    assert(token.type == TOKEN_NUMBER_INT);
    assert(token.value.intValue == 42);

    // underscore directly after zero
    token = get_token("0_");
    assert(token.type == TOKEN_ERROR);

    // multiple leading zeros
    token = get_token("00");
    assert(token.type == TOKEN_ERROR);

    // underscore after valid group
    token = get_token("12_");
    assert(token.type == TOKEN_ERROR);

    // multiple underscore groups
    token = get_token("1_2_3_4");
    assert(token.type == TOKEN_NUMBER_INT);
    assert(token.value.intValue == 1234);

    // longer number
    token = get_token("123456789");
    assert(token.type == TOKEN_NUMBER_INT);
    assert(token.value.intValue == 123456789);

    // value larger than 32-bit signed int
    token = get_token("2147483648");
    assert(token.type == TOKEN_NUMBER_INT);
    assert(token.value.intValue == 2147483648LL);

    // large value with underscores
    token = get_token("2_147_483_648");
    assert(token.type == TOKEN_NUMBER_INT);
    assert(token.value.intValue == 2147483648LL);

    // AI-assisted code
    // Prompt: "Pridej test hranicni hodnoty long long a test integer overflow,
    // ktery musi skoncit TOKEN_ERROR."

    // maximum signed 64-bit integer
    token = get_token("9223372036854775807");
    assert(token.type == TOKEN_NUMBER_INT);
    assert(token.value.intValue == 9223372036854775807LL);

    // integer overflow
    token = get_token("9223372036854775808");
    assert(token.type == TOKEN_ERROR);

    printf("Integer tests passed\n");

    return 0;
}