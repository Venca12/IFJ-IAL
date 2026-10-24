/**
 * @file test_lexer_keywords.c
 * @brief Tests for lexer keywords
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Otestujme rozliseni identifikatoru a klicovych slov."

#include "lexer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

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

// AI-assisted code
// Prompt: "Posli mi test, ktery otestuje vsechny keywords."

static void test_keyword(const char *text, TokenType expectedType)
{
    Token token = get_token(text);

    assert(token.type == expectedType);
}

int main(void)
{
    Token token;

    token = get_token("if");
    assert(token.type == TOKEN_KW_IF);

    token = get_token("while");
    assert(token.type == TOKEN_KW_WHILE);

    token = get_token("Int");
    assert(token.type == TOKEN_KW_INT);

    // similar text is still identifier
    token = get_token("ifx");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "ifx") == 0);
    token_free(&token);

    // similar text starting with "for" is still identifier
    token = get_token("format");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "format") == 0);
    token_free(&token);

    // language is case-sensitive
    token = get_token("If");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "If") == 0);
    token_free(&token);

    // AI-assisted code
    // Prompt: "Over, ze lowercase boolean neni keyword."
    token = get_token("boolean");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "boolean") == 0);
    token_free(&token);

    // uppercase True is not a keyword
    token = get_token("True");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "True") == 0);
    token_free(&token);

    // uppercase False is not a keyword
    token = get_token("False");
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.value.text, "False") == 0);
    token_free(&token);

    test_keyword("def", TOKEN_KW_DEF);
    test_keyword("do", TOKEN_KW_DO);
    test_keyword("Double", TOKEN_KW_DOUBLE);
    test_keyword("else", TOKEN_KW_ELSE);
    test_keyword("if", TOKEN_KW_IF);
    test_keyword("import", TOKEN_KW_IMPORT);
    test_keyword("Int", TOKEN_KW_INT);
    test_keyword("return", TOKEN_KW_RETURN);
    test_keyword("String", TOKEN_KW_STRING);
    test_keyword("then", TOKEN_KW_THEN);
    test_keyword("Unit", TOKEN_KW_UNIT);
    test_keyword("val", TOKEN_KW_VAL);
    test_keyword("var", TOKEN_KW_VAR);
    test_keyword("while", TOKEN_KW_WHILE);

    // AI-assisted code
    // Prompt: "Pridej test keywordu Boolean"
    test_keyword("Boolean", TOKEN_KW_BOOLEAN);

    // AI-assisted code
    // Prompt: "Pridej test keywordu for."
    test_keyword("for", TOKEN_KW_FOR);

    // AI-assisted code
    // Prompt: "Pridej test keywordu true."
    test_keyword("true", TOKEN_KW_TRUE);

    // AI-assisted code
    // Prompt: "Pridej test keywordu false."
    test_keyword("false", TOKEN_KW_FALSE);

    printf("Keyword tests passed\n");

    return 0;
}
