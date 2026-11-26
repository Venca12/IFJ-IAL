/**
 * @file lexer.h
 * @brief Interface for lexical analyzer of IFJ26
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted suggestion: ChatGPT suggested using a standard header guard
// when helping me prepare the initial lexer.h structure.
// Prompt: "co dela vubec ifndef"
#ifndef LEXER_H
#define LEXER_H
#define LEXER_MAX_INDENT_DEPTH 128

#include <stdbool.h>
#include <stdio.h>

typedef enum
{
    // identifiers
    TOKEN_IDENTIFIER,

    // keywords - basic assignment
    TOKEN_KW_DEF,
    TOKEN_KW_DO,
    TOKEN_KW_DOUBLE,
    TOKEN_KW_ELSE,
    TOKEN_KW_IF,
    TOKEN_KW_IMPORT,
    TOKEN_KW_INT,
    TOKEN_KW_RETURN,
    TOKEN_KW_STRING,
    TOKEN_KW_THEN,
    TOKEN_KW_UNIT,
    TOKEN_KW_VAL,
    TOKEN_KW_VAR,
    TOKEN_KW_WHILE,

    // literals
    TOKEN_NUMBER_INT,
    TOKEN_NUMBER_DOUBLE,
    TOKEN_STRING,

    // arithmetic operators
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_STAR,
    TOKEN_DIVIDE,

    // relational operators
    TOKEN_EQUAL,
    TOKEN_NOT_EQUAL,
    TOKEN_LESS,
    TOKEN_LESS_EQUAL,
    TOKEN_GREATER,
    TOKEN_GREATER_EQUAL,

    // assignment
    TOKEN_ASSIGN,

    // symbols
    TOKEN_DOT,
    TOKEN_COLON,
    TOKEN_SEMICOLON,
    TOKEN_COMMA,
    TOKEN_LEFT_PAREN,
    TOKEN_RIGHT_PAREN,

    // main annotation
    TOKEN_MAIN,

    // logical lines and indentation
    TOKEN_EOL,
    TOKEN_INDENT,
    TOKEN_DEDENT,

    // extension
    TOKEN_ARROW,
    TOKEN_KW_BOOLEAN,
    TOKEN_KW_FOR,
    TOKEN_KW_TRUE,
    TOKEN_KW_FALSE,
    TOKEN_NOT,
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_LEFT_ARROW,

    // end of input and lexical error
    TOKEN_EOF,
    TOKEN_ERROR,

    // standalone underscore
    TOKEN_UNDERSCORE

} TokenType;

typedef union {
    char *text;
    long long intValue;
    double doubleValue;

} TokenValue;

typedef struct
{
    TokenType type;
    TokenValue value;
    unsigned int line;

} Token;

typedef struct
{
    FILE *input;
    unsigned int line;
    bool reachedEOF;
    bool hasError;
    unsigned int parenDepth;
    bool lineHasToken;

    // indentation
    unsigned int indentStack[LEXER_MAX_INDENT_DEPTH];
    unsigned int indentTop;
    unsigned int pendingDedents;
    bool pendingDivide;
    unsigned int lineIndent;
    bool indentProcessed;
    bool indentPrefixOpen;
    bool leadingIndentTab;

    // indentation of the first physical line of current logical line
    unsigned int logicalLineIndent;

    // indentation after newline inside parentheses
    unsigned int continuationIndent;

    bool checkContinuationIndent;
    bool continuationHasTab;

    // true while reading indentation at start of continuation line
    bool continuationPrefixOpen;

} Lexer;

void lexer_init(Lexer *lexer, FILE *input);

Token lexer_next_token(Lexer *lexer);

void token_free(Token *token);

#endif