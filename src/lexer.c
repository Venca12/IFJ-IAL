/**
 * @file lexer.c
 * @brief Lexical analyzer for IFJ26
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

#include "lexer.h"
#include <stdlib.h>
#include <string.h>

// checks if character can be the first character of identifier
static bool is_identifier_start(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

// checks if character can be part of identifier
static bool is_identifier_char(int c)
{
    return is_identifier_start(c) || (c >= '0' && c <= '9');
}

// returns token type for identifier or keyword
static TokenType identifier_type(const char *text)
{
    if (strcmp(text, "def") == 0)
    {
        return TOKEN_KW_DEF;
    }

    if (strcmp(text, "do") == 0)
    {
        return TOKEN_KW_DO;
    }

    if (strcmp(text, "Double") == 0)
    {
        return TOKEN_KW_DOUBLE;
    }

    if (strcmp(text, "else") == 0)
    {
        return TOKEN_KW_ELSE;
    }

    if (strcmp(text, "if") == 0)
    {
        return TOKEN_KW_IF;
    }

    if (strcmp(text, "import") == 0)
    {
        return TOKEN_KW_IMPORT;
    }

    if (strcmp(text, "Int") == 0)
    {
        return TOKEN_KW_INT;
    }

    if (strcmp(text, "return") == 0)
    {
        return TOKEN_KW_RETURN;
    }

    if (strcmp(text, "String") == 0)
    {
        return TOKEN_KW_STRING;
    }

    if (strcmp(text, "then") == 0)
    {
        return TOKEN_KW_THEN;
    }

    if (strcmp(text, "Unit") == 0)
    {
        return TOKEN_KW_UNIT;
    }

    if (strcmp(text, "val") == 0)
    {
        return TOKEN_KW_VAL;
    }

    if (strcmp(text, "var") == 0)
    {
        return TOKEN_KW_VAR;
    }

    if (strcmp(text, "while") == 0)
    {
        return TOKEN_KW_WHILE;
    }

    return TOKEN_IDENTIFIER;
}

/*
    reads identifier from input
    returns TOKEN_IDENTIFIER with its text
*/
static Token read_identifier(Lexer *lexer, int firstChar)
{
    Token token;
    token.type = TOKEN_ERROR;
    token.line = lexer->line;
    token.value.text = NULL;

    size_t capacity = 16;
    size_t length = 0;

    char *text = malloc(capacity);

    if (text == NULL)
    {
        lexer->hasError = true;
        return token;
    }

    int c = firstChar;

    while (is_identifier_char(c))
    {
        if (length + 1 >= capacity)
        {
            capacity *= 2;

            char *newText = realloc(text, capacity);

            if (newText == NULL)
            {
                free(text);
                lexer->hasError = true;
                return token;
            }

            text = newText;
        }

        text[length++] = (char)c;
        c = fgetc(lexer->input);
    }

    text[length] = '\0';

    if (c == EOF)
    {
        lexer->reachedEOF = true;
    }
    else
    {
        ungetc(c, lexer->input);
    }

    // "_" alone is not a valid identifier
    if (length == 1 && text[0] == '_')
    {
        free(text);
        lexer->hasError = true;
        return token;
    }

    token.type = identifier_type(text);

    if (token.type == TOKEN_IDENTIFIER)
    {
        token.value.text = text;
    }
    else
    {
        free(text);
    }

    return token;
}

/*
    initializes lexer before reading the first token
    input is the input file with source code
*/
void lexer_init(Lexer *lexer, FILE *input)
{
    lexer->input = input;
    lexer->line = 1;
    lexer->reachedEOF = false;
    lexer->hasError = false;
}

/*
    reads and returns next token from input
    for now it recognizes identifiers and EOF
*/
Token lexer_next_token(Lexer *lexer)
{
    Token token;
    token.type = TOKEN_ERROR;
    token.line = lexer->line;
    token.value.text = NULL;

    // after lexical error return error again
    if (lexer->hasError)
    {
        return token;
    }

    // EOF was already reached
    if (lexer->reachedEOF)
    {
        token.type = TOKEN_EOF;
        return token;
    }

    int c = fgetc(lexer->input);

    // end of input
    if (c == EOF)
    {
        lexer->reachedEOF = true;
        token.type = TOKEN_EOF;
        return token;
    }

    // identifier
    if (is_identifier_start(c))
    {
        return read_identifier(lexer, c);
    }

    // other token types will be added later

    lexer->hasError = true;
    return token;
}

// frees dynamically allocated token memory
void token_free(Token *token)
{
    if (token->type == TOKEN_IDENTIFIER || token->type == TOKEN_STRING)
    {
        free(token->value.text);
        token->value.text = NULL;
    }
}