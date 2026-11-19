/**
 * @file test_lexer_symbols.c
 * @brief Tests for lexer operators and symbols
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor test_lexer_symbols.c, ktery otestuje kazdy operator a symbol zvlast a vypise PASS nebo FAIL."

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

static int test_symbol(const char *input, TokenType expectedType, const char *name)
{
    Token token = get_token(input);

    if (token.type == expectedType)
    {
        // printf("PASS: %s\n", name);
        return 0;
    }

    printf("FAIL: %s\n", name);
    return 1;
}

// AI-assisted code
// Prompt: "Pridej testy, ktere kompletne proveri rozpoznavani @main vcetne toho, ze lexer nevezme nasledujici token."

static int test_two_tokens(const char *input, TokenType expectedFirst, TokenType expectedSecond, const char *name)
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

    bool passed = first.type == expectedFirst &&
                second.type == expectedSecond;

    // AI-assisted code
    // Prompt: "Oprav memory leak v test_two_tokens tak, aby se oba tokeny
    // po vyhodnoceni testu uvolnily pomoci token_free()."

    token_free(&first);
    token_free(&second);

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

    failed += test_symbol("+", TOKEN_PLUS, "+");
    failed += test_symbol("-", TOKEN_MINUS, "-");
    failed += test_symbol("*", TOKEN_STAR, "*");
    failed += test_symbol("/", TOKEN_DIVIDE, "/");

    failed += test_symbol("=", TOKEN_ASSIGN, "=");
    failed += test_symbol("==", TOKEN_EQUAL, "==");
    failed += test_symbol("!=", TOKEN_NOT_EQUAL, "!=");

    failed += test_symbol("<", TOKEN_LESS, "<");
    failed += test_symbol("<=", TOKEN_LESS_EQUAL, "<=");
    failed += test_symbol(">", TOKEN_GREATER, ">");
    failed += test_symbol(">=", TOKEN_GREATER_EQUAL, ">=");

    failed += test_symbol(".", TOKEN_DOT, ".");
    failed += test_symbol(":", TOKEN_COLON, ":");
    failed += test_symbol(";", TOKEN_SEMICOLON, ";");
    failed += test_symbol(",", TOKEN_COMMA, ",");

    failed += test_symbol("(", TOKEN_LEFT_PAREN, "(");
    failed += test_symbol(")", TOKEN_RIGHT_PAREN, ")");
    failed += test_symbol("@main", TOKEN_MAIN, "@main");

    // AI-assisted code
    // Prompt: "Dej mi dalsi testy na ! a @main."

    // NOT operator
    failed += test_symbol("!", TOKEN_NOT, "! alone");
    failed += test_two_tokens("!a", TOKEN_NOT, TOKEN_IDENTIFIER, "!a");
    failed += test_two_tokens("!!", TOKEN_NOT, TOKEN_NOT, "!!");

    // invalid @main variants
    failed += test_symbol("@", TOKEN_ERROR, "@ alone");
    failed += test_symbol("@m", TOKEN_ERROR, "@m");
    failed += test_symbol("@ma", TOKEN_ERROR, "@ma");
    failed += test_symbol("@mai", TOKEN_ERROR, "@mai");
    failed += test_symbol("@max", TOKEN_ERROR, "@max");
    failed += test_symbol("@Main", TOKEN_ERROR, "@Main");
    failed += test_symbol("@ main", TOKEN_ERROR, "@ main");

    // AI-assisted code
    // Prompt: "Zkontroluj, jestli je moje rozpoznani @main opravdu spravne, a navrhni dalsi edge-case testy."

    failed += test_symbol("@mainx", TOKEN_ERROR, "@mainx");
    failed += test_symbol("@main1", TOKEN_ERROR, "@main1");
    failed += test_symbol("@main_", TOKEN_ERROR, "@main_");

    // AI-assisted code
    // Prompt: "Pridej testy, ktere kompletne proveri rozpoznavani @main vcetne toho, ze lexer nevezme nasledujici
    // token."

    // valid @main boundaries
    failed += test_symbol("@main ", TOKEN_MAIN, "@main followed by space");
    failed += test_symbol("@main\n", TOKEN_MAIN, "@main followed by newline");

    failed += test_two_tokens("@main(", TOKEN_MAIN, TOKEN_LEFT_PAREN, "@main(");
    failed += test_two_tokens("@main)", TOKEN_MAIN, TOKEN_RIGHT_PAREN, "@main)");
    failed += test_two_tokens("@main+", TOKEN_MAIN, TOKEN_PLUS, "@main+");
    failed += test_two_tokens("@main-", TOKEN_MAIN, TOKEN_MINUS, "@main-");
    failed += test_two_tokens("@main*", TOKEN_MAIN, TOKEN_STAR, "@main*");
    failed += test_two_tokens("@main/", TOKEN_MAIN, TOKEN_DIVIDE, "@main/");
    failed += test_two_tokens("@main=", TOKEN_MAIN, TOKEN_ASSIGN, "@main=");
    failed += test_two_tokens("@main==", TOKEN_MAIN, TOKEN_EQUAL, "@main==");
    failed += test_two_tokens("@main<", TOKEN_MAIN, TOKEN_LESS, "@main<");
    failed += test_two_tokens("@main>", TOKEN_MAIN, TOKEN_GREATER, "@main>");
    failed += test_two_tokens("@main:", TOKEN_MAIN, TOKEN_COLON, "@main:");
    failed += test_two_tokens("@main;", TOKEN_MAIN, TOKEN_SEMICOLON, "@main;");
    failed += test_two_tokens("@main,", TOKEN_MAIN, TOKEN_COMMA, "@main,");
    failed += test_two_tokens("@main.", TOKEN_MAIN, TOKEN_DOT, "@main.");

    // invalid continuation after @main
    failed += test_symbol("@mainA", TOKEN_ERROR, "@mainA");
    failed += test_symbol("@main0", TOKEN_ERROR, "@main0");
    failed += test_symbol("@mainabc", TOKEN_ERROR, "@mainabc");
    failed += test_symbol("@main_foo", TOKEN_ERROR, "@main_foo");

    // wrong characters inside @main
    failed += test_symbol("@xain", TOKEN_ERROR, "@xain");
    failed += test_symbol("@mxin", TOKEN_ERROR, "@mxin");
    failed += test_symbol("@maxn", TOKEN_ERROR, "@maxn");
    failed += test_symbol("@maix", TOKEN_ERROR, "@maix");

    // other invalid uses of @
    failed += test_symbol("@@main", TOKEN_ERROR, "@@main");
    failed += test_symbol("@1main", TOKEN_ERROR, "@1main");
    failed += test_symbol("@_main", TOKEN_ERROR, "@_main");

    if (failed == 0)
    {
        printf("Symbol tests passed\n");
        return 0;
    }

    printf("%d symbol tests failed\n", failed);
    return 1;
}