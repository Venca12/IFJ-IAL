/**
 * @file lexer.c
 * @brief Lexical analyzer for IFJ26
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

#include "lexer.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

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

// checks if character is a digit
static bool is_digit(int c)
{
    return c >= '0' && c <= '9';
}

// adds one character to number text
static bool append_number_char(char **text, size_t *length, size_t *capacity, char c)
{
    if (*length + 1 >= *capacity)
    {
        *capacity *= 2;

        char *newText = realloc(*text, *capacity);

        if (newText == NULL)
        {
            return false;
        }

        *text = newText;
    }

    (*text)[(*length)++] = c;
    (*text)[*length] = '\0';

    return true;
}

#pragma region identifier_type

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

    if (strcmp(text, "Boolean") == 0)
    {
        return TOKEN_KW_BOOLEAN;
    }

    if (strcmp(text, "for") == 0)
    {
        return TOKEN_KW_FOR;
    }

    if (strcmp(text, "true") == 0)
    {
        return TOKEN_KW_TRUE;
    }

    if (strcmp(text, "false") == 0)
    {
        return TOKEN_KW_FALSE;
    }

    return TOKEN_IDENTIFIER;
}

#pragma endregion

#pragma region read_identifier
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
#pragma endregion

static Token read_double_literal(Lexer *lexer, char *numberText, size_t length, size_t capacity, int c);

#pragma region read_int_literal
// reads integer literal from input
static Token read_int_literal(Lexer *lexer, int firstChar)
{
    Token token;
    token.type = TOKEN_NUMBER_INT;
    token.line = lexer->line;
    token.value.intValue = firstChar - '0';

    size_t capacity = 16;
    size_t length = 0;

    char *numberText = malloc(capacity);

    if (numberText == NULL)
    {
        token.type = TOKEN_ERROR;
        lexer->hasError = true;
        return token;
    }

    numberText[0] = '\0';

    if (!append_number_char(&numberText, &length, &capacity, (char)firstChar))
    {
        free(numberText);
        token.type = TOKEN_ERROR;
        lexer->hasError = true;
        return token;
    }

    int c = fgetc(lexer->input);

    // non zero literal cannot start with zero
    if (firstChar == '0')
    {
        if (c == '.' || c == 'e' || c == 'E')
        {
            return read_double_literal(
                lexer, numberText, length, capacity, c);
        }

        // hexadecimal, binary and octal prefixes are not supported
        if (c == 'x' || c == 'X' || c == 'b' || c == 'B' ||
            c == 'o' || c == 'O')
        {
            free(numberText);
            token.type = TOKEN_ERROR;
            lexer->hasError = true;
            return token;
        }

        if (is_digit(c) || c == '_')
        {
            free(numberText);
            token.type = TOKEN_ERROR;
            lexer->hasError = true;
            return token;
        }

        // unsupported numeric suffix
        if (c == 'L' || c == 'l' || c == 'f' || c == 'F')
        {
            free(numberText);
            token.type = TOKEN_ERROR;
            lexer->hasError = true;
            return token;
        }

        errno = 0;
        char *endPtr = NULL;

        long long value = strtoll(numberText, &endPtr, 10);

        // checks integer overflow and complete conversion
        if (errno == ERANGE || endPtr == numberText || *endPtr != '\0')
        {
            free(numberText);
            token.type = TOKEN_ERROR;
            lexer->hasError = true;
            return token;
        }

        token.value.intValue = value;

        if (c == EOF)
        {
            lexer->reachedEOF = true;
        }
        else
        {
            ungetc(c, lexer->input);
        }

        free(numberText);
        return token;
    }

    while (is_digit(c) || c == '_')
    {
        if (c == '_')
        {
            int next = fgetc(lexer->input);

            // underscore must be between two digits
            if (!is_digit(next))
            {
                free(numberText);
                token.type = TOKEN_ERROR;
                lexer->hasError = true;

                if (next == EOF)
                {
                    lexer->reachedEOF = true;
                }

                return token;
            }

            if (!append_number_char(
                    &numberText, &length, &capacity, (char)next))
            {
                free(numberText);
                token.type = TOKEN_ERROR;
                lexer->hasError = true;
                return token;
            }

            c = fgetc(lexer->input);
            continue;
        }

        if (!append_number_char(
                &numberText, &length, &capacity, (char)c))
        {
            free(numberText);
            token.type = TOKEN_ERROR;
            lexer->hasError = true;
            return token;
        }

        c = fgetc(lexer->input);
    }

    if (c == '.' || c == 'e' || c == 'E')
    {
        return read_double_literal(
            lexer, numberText, length, capacity, c);
    }

    // unsupported numeric suffix
    if (c == 'L' || c == 'l' || c == 'f' || c == 'F')
    {
        free(numberText);
        token.type = TOKEN_ERROR;
        lexer->hasError = true;
        return token;
    }

    errno = 0;
    char *endPtr = NULL;

    long long value = strtoll(numberText, &endPtr, 10);

    // checks integer overflow and complete conversion
    if (errno == ERANGE || endPtr == numberText || *endPtr != '\0')
    {
        free(numberText);
        token.type = TOKEN_ERROR;
        lexer->hasError = true;
        return token;
    }

    token.value.intValue = value;

    if (c == EOF)
    {
        lexer->reachedEOF = true;
    }
    else
    {
        ungetc(c, lexer->input);
    }

    free(numberText);
    return token;
}
#pragma endregion

// reads Double literal from input
static Token read_double_literal(Lexer *lexer, char *numberText,
                                 size_t length, size_t capacity, int c)
{
    Token token;
    token.type = TOKEN_NUMBER_DOUBLE;
    token.line = lexer->line;
    token.value.doubleValue = 0.0;

    // decimal part
    if (c == '.')
    {
        if (!append_number_char(&numberText, &length, &capacity, '.'))
        {
            free(numberText);
            token.type = TOKEN_ERROR;
            lexer->hasError = true;
            return token;
        }

        c = fgetc(lexer->input);

        // one digit must follow decimal point
        if (!is_digit(c))
        {
            free(numberText);
            token.type = TOKEN_ERROR;
            lexer->hasError = true;

            if (c == EOF)
            {
                lexer->reachedEOF = true;
            }

            return token;
        }

        while (is_digit(c) || c == '_')
        {
            if (c == '_')
            {
                int next = fgetc(lexer->input);

                // underscore must be between two digits
                if (!is_digit(next))
                {
                    free(numberText);
                    token.type = TOKEN_ERROR;
                    lexer->hasError = true;

                    if (next == EOF)
                    {
                        lexer->reachedEOF = true;
                    }

                    return token;
                }

                if (!append_number_char(
                        &numberText, &length, &capacity, (char)next))
                {
                    free(numberText);
                    token.type = TOKEN_ERROR;
                    lexer->hasError = true;
                    return token;
                }

                c = fgetc(lexer->input);
                continue;
            }

            if (!append_number_char(
                    &numberText, &length, &capacity, (char)c))
            {
                free(numberText);
                token.type = TOKEN_ERROR;
                lexer->hasError = true;
                return token;
            }

            c = fgetc(lexer->input);
        }
    }

    // exponent
    if (c == 'e' || c == 'E')
    {
        if (!append_number_char(
                &numberText, &length, &capacity, (char)c))
        {
            free(numberText);
            token.type = TOKEN_ERROR;
            lexer->hasError = true;
            return token;
        }

        c = fgetc(lexer->input);

        if (c == '+' || c == '-')
        {
            if (!append_number_char(
                    &numberText, &length, &capacity, (char)c))
            {
                free(numberText);
                token.type = TOKEN_ERROR;
                lexer->hasError = true;
                return token;
            }

            c = fgetc(lexer->input);
        }

        // exponent must contain at least one digit
        if (!is_digit(c))
        {
            free(numberText);
            token.type = TOKEN_ERROR;
            lexer->hasError = true;

            if (c == EOF)
            {
                lexer->reachedEOF = true;
            }

            return token;
        }

        while (is_digit(c) || c == '_')
        {
            if (c == '_')
            {
                int next = fgetc(lexer->input);

                // underscore must be between two digits
                if (!is_digit(next))
                {
                    free(numberText);
                    token.type = TOKEN_ERROR;
                    lexer->hasError = true;

                    if (next == EOF)
                    {
                        lexer->reachedEOF = true;
                    }

                    return token;
                }

                if (!append_number_char(
                        &numberText, &length, &capacity, (char)next))
                {
                    free(numberText);
                    token.type = TOKEN_ERROR;
                    lexer->hasError = true;
                    return token;
                }

                c = fgetc(lexer->input);
                continue;
            }

            if (!append_number_char(
                    &numberText, &length, &capacity, (char)c))
            {
                free(numberText);
                token.type = TOKEN_ERROR;
                lexer->hasError = true;
                return token;
            }

            c = fgetc(lexer->input);
        }
    }

    // optional Double suffix
    if (c == 'd' || c == 'D')
    {
        c = fgetc(lexer->input);
    }

    // f/F suffix is not supported
    if (c == 'f' || c == 'F')
    {
        free(numberText);
        token.type = TOKEN_ERROR;
        lexer->hasError = true;
        return token;
    }

    char *endPtr = NULL;
    token.value.doubleValue = strtod(numberText, &endPtr);

    // complete literal must be converted and must fit into Double
    if (endPtr == numberText || *endPtr != '\0' ||
        !isfinite(token.value.doubleValue))
    {
        free(numberText);
        token.type = TOKEN_ERROR;
        lexer->hasError = true;
        return token;
    }

    free(numberText);

    if (c == EOF)
    {
        lexer->reachedEOF = true;
    }
    else
    {
        ungetc(c, lexer->input);
    }

    return token;
}

// reads multiline String literal from input
static Token read_multiline_string_literal(Lexer *lexer)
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

    int quoteCount = 0;

    while (true)
    {
        int c = fgetc(lexer->input);

        // multiline String was not closed
        if (c == EOF)
        {
            free(text);
            lexer->reachedEOF = true;
            lexer->hasError = true;
            return token;
        }

        if (c == '"')
        {
            quoteCount++;

            if (quoteCount == 3)
            {
                break;
            }

            continue;
        }

        // allocate space for quotes, character and '\0'
        while (length + (size_t)quoteCount + 2 > capacity)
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

        // one or two quotes are part of String content
        while (quoteCount > 0)
        {
            text[length++] = '"';
            quoteCount--;
        }

        text[length++] = (char)c;

        if (c == '\n')
        {
            lexer->line++;
        }
    }

    text[length] = '\0';

    token.type = TOKEN_STRING;
    token.value.text = text;

    return token;
}

// reads single line String literal from input
static Token read_string_literal(Lexer *lexer)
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

    int c = fgetc(lexer->input);

    if (c == '"')
    {
        int next = fgetc(lexer->input);

        // """ starts multiline String
        if (next == '"')
        {
            free(text);
            return read_multiline_string_literal(lexer);
        }

        // "" is empty single line String
        if (next == EOF)
        {
            lexer->reachedEOF = true;
        }
        else
        {
            ungetc(next, lexer->input);
        }

        text[0] = '\0';

        token.type = TOKEN_STRING;
        token.value.text = text;

        return token;
    }

    while (c != '"')
    {

        // String cannot continue to another physical line
        if (c == '\n' || c == '\r')
        {
            free(text);
            lexer->hasError = true;
            return token;
        }

        // String was not closed
        if (c == EOF)
        {
            free(text);
            lexer->reachedEOF = true;
            lexer->hasError = true;
            return token;
        }

        char value;

        if (c == '\\')
        {
            int next = fgetc(lexer->input);

            if (next == EOF)
            {
                free(text);
                lexer->reachedEOF = true;
                lexer->hasError = true;
                return token;
            }

            switch (next)
            {
            case '\\':
                value = '\\';
                break;

            case '"':
                value = '"';
                break;

            case 'n':
                value = '\n';
                break;

            case 'r':
                value = '\r';
                break;

            case 't':
                value = '\t';
                break;

            default:
                free(text);
                lexer->hasError = true;
                return token;
            }
        }
        else
        {
            value = (char)c;
        }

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

        text[length++] = value;
        c = fgetc(lexer->input);
    }

    text[length] = '\0';

    token.type = TOKEN_STRING;
    token.value.text = text;

    return token;
}

// reset line indentation
static void reset_line_indentation(Lexer *lexer)
{
    lexer->lineIndent = 0;
    lexer->indentProcessed = false;
    lexer->indentPrefixOpen = true;
    lexer->leadingIndentTab = false;
}

// starts checking indentation after newline inside parentheses
static void start_continuation_check(Lexer *lexer)
{
    lexer->checkContinuationIndent = true;
    lexer->continuationIndent = 0;
    lexer->continuationHasTab = false;
    lexer->continuationPrefixOpen = true;
}

// checks indentation before first real token on continuation line
static bool validate_continuation_indentation(Lexer *lexer, Token *token)
{
    if (!lexer->checkContinuationIndent)
    {
        return false;
    }

    // continuation must be deeper than start of logical line
    if (lexer->continuationHasTab || lexer->continuationIndent <= lexer->logicalLineIndent)
    {
        lexer->hasError = true;
        token->type = TOKEN_ERROR;
        return true;
    }

    lexer->checkContinuationIndent = false;
    lexer->continuationPrefixOpen = false;

    return false;
}

// process of indentation
static bool process_indentation(Lexer *lexer, Token *token)
{
    unsigned int currentIndent = lexer->indentStack[lexer->indentTop];

    // same indentation
    if (lexer->lineIndent == currentIndent)
    {
        return false;
    }

    // deeper indentation
    if (lexer->lineIndent > currentIndent)
    {
        if (lexer->indentTop + 1 >= LEXER_MAX_INDENT_DEPTH)
        {
            lexer->hasError = true;
            token->type = TOKEN_ERROR;
            return true;
        }

        lexer->indentTop++;
        lexer->indentStack[lexer->indentTop] = lexer->lineIndent;

        token->type = TOKEN_INDENT;
        return true;
    }

    // lower indentation
    unsigned int dedentCount = 0;

    while (lexer->indentTop > 0 && lexer->lineIndent < lexer->indentStack[lexer->indentTop])
    {
        lexer->indentTop--;
        dedentCount++;
    }

    // indentation must return to an existing level
    if (lexer->lineIndent != lexer->indentStack[lexer->indentTop])
    {
        lexer->hasError = true;
        token->type = TOKEN_ERROR;
        return true;
    }

    lexer->pendingDedents = dedentCount - 1;
    token->type = TOKEN_DEDENT;

    return true;
}

// finishes input and closes remaining indentation levels
static Token finish_eof(Lexer *lexer)
{
    Token token;
    token.type = TOKEN_EOF;
    token.line = lexer->line;
    token.value.text = NULL;

    lexer->reachedEOF = true;

    // close one remaining indentation level before EOF
    if (lexer->indentTop > 0)
    {
        lexer->indentTop--;
        token.type = TOKEN_DEDENT;
    }

    return token;
}

// reads line comment until EOL
static Token read_line_comment(Lexer *lexer)
{
    Token token;

    token.type = TOKEN_ERROR;
    token.line = lexer->line;
    token.value.text = NULL;

    int c = fgetc(lexer->input);

    while (c != '\n' && c != EOF)
    {
        c = fgetc(lexer->input);
    }

    if (c == '\n')
    {
        unsigned int eolLine = lexer->line;
        lexer->line++;

        // comment ended physical line inside parentheses
        if (lexer->parenDepth > 0)
        {
            start_continuation_check(lexer);
            return lexer_next_token(lexer);
        }

        // comment only logical line is ignored
        if (!lexer->lineHasToken)
        {
            reset_line_indentation(lexer);
            return lexer_next_token(lexer);
        }

        lexer->lineHasToken = false;
        reset_line_indentation(lexer);

        token.type = TOKEN_EOL;
        token.line = eolLine;

        return token;
    }

    // comment ends at EOF
    return finish_eof(lexer);
}

// reads block comment from input
static Token read_block_comment(Lexer *lexer)
{
    Token token;

    token.type = TOKEN_ERROR;
    token.line = lexer->line;
    token.value.text = NULL;

    int depth = 1;
    bool hasNewline = false;

    int c = fgetc(lexer->input);

    while (depth > 0)
    {
        // block comment was not closed
        if (c == EOF)
        {
            lexer->reachedEOF = true;
            lexer->hasError = true;
            return token;
        }

        if (c == '\n')
        {
            lexer->line++;
            hasNewline = true;

            c = fgetc(lexer->input);
            continue;
        }

        // start of nested block comment
        if (c == '/')
        {
            int next = fgetc(lexer->input);

            if (next == '*')
            {
                depth++;
                c = fgetc(lexer->input);
                continue;
            }

            if (next != EOF)
            {
                ungetc(next, lexer->input);
            }
        }

        // end of block comment
        else if (c == '*')
        {
            int next = fgetc(lexer->input);

            if (next == '/')
            {
                depth--;

                if (depth == 0)
                {
                    break;
                }

                c = fgetc(lexer->input);
                continue;
            }

            if (next != EOF)
            {
                ungetc(next, lexer->input);
            }
        }

        c = fgetc(lexer->input);
    }

    // comment without newline works like whitespace
    if (!hasNewline)
    {
        // spaces after the comment are not indentation
        lexer->indentPrefixOpen = false;
        return lexer_next_token(lexer);
    }

    // after multiline block comment only whitespace can follow
    c = fgetc(lexer->input);

    while (c == ' ' || c == '\t' || c == '\r')
    {
        c = fgetc(lexer->input);
    }

    if (c == '\n')
    {
        unsigned int eolLine = lexer->line;
        lexer->line++;

        // multiline comment ended physical line inside parentheses
        if (lexer->parenDepth > 0)
        {
            start_continuation_check(lexer);
            return lexer_next_token(lexer);
        }

        // comment only logical line is ignored
        if (!lexer->lineHasToken)
        {
            reset_line_indentation(lexer);
            return lexer_next_token(lexer);
        }

        lexer->lineHasToken = false;
        reset_line_indentation(lexer);

        token.type = TOKEN_EOL;
        token.line = eolLine;

        return token;
    }

    if (c == EOF)
    {
        lexer->reachedEOF = true;

        // no EOL token is needed when comment does not finish a statement
        if (!lexer->lineHasToken || lexer->parenDepth > 0)
        {
            return finish_eof(lexer);
        }

        lexer->lineHasToken = false;
        token.type = TOKEN_EOL;

        return token;
    }

    // token after multiline block comment on the same line is invalid
    lexer->hasError = true;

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
    lexer->parenDepth = 0;
    lexer->lineHasToken = false;

    lexer->indentStack[0] = 0;
    lexer->indentTop = 0;
    lexer->pendingDedents = 0;
    lexer->pendingDivide = false;

    reset_line_indentation(lexer);

    lexer->logicalLineIndent = 0;
    lexer->continuationIndent = 0;
    lexer->checkContinuationIndent = false;
    lexer->continuationHasTab = false;
    lexer->continuationPrefixOpen = false;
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

    // returns remaining DEDENT tokens
    if (lexer->pendingDedents > 0)
    {
        lexer->pendingDedents--;

        token.type = TOKEN_DEDENT;
        token.line = lexer->line;

        return token;
    }

    // returns pending divide token after indentation
    if (lexer->pendingDivide)
    {
        lexer->pendingDivide = false;
        lexer->lineHasToken = true;
        token.type = TOKEN_DIVIDE;
        return token;
    }

    // EOF was already reached while finishing previous token
    if (lexer->reachedEOF)
    {
        return finish_eof(lexer);
    }

    int c;

    while (true)
    {
        c = fgetc(lexer->input);

        // reads whitespace before next token
        while (c == ' ' || c == '\t' || c == '\r')
        {
            // count indentation after newline inside parentheses
            if (lexer->checkContinuationIndent && lexer->continuationPrefixOpen)
            {
                if (c == ' ')
                {
                    lexer->continuationIndent++;
                }
                else if (c == '\t')
                {
                    lexer->continuationHasTab = true;
                }
            }

            // count normal indentation at start of logical line
            else if (!lexer->lineHasToken && !lexer->indentProcessed && lexer->parenDepth == 0 &&
                     lexer->indentPrefixOpen)
            {
                if (c == ' ')
                {
                    lexer->lineIndent++;
                }
                else if (c == '\t')
                {
                    lexer->leadingIndentTab = true;
                }
            }

            c = fgetc(lexer->input);
        }

        // end of input
        if (c == EOF)
        {
            return finish_eof(lexer);
        }

        // physical newline
        if (c == '\n')
        {
            unsigned int eolLine = lexer->line;
            lexer->line++;

            // newline inside parentheses does not end logical line
            if (lexer->parenDepth > 0)
            {
                start_continuation_check(lexer); // next physical line must have deeper indentation
                continue;
            }

            // empty line or whitespace only line is ignored
            if (!lexer->lineHasToken)
            {
                reset_line_indentation(lexer);
                continue;
            }

            lexer->lineHasToken = false;
            reset_line_indentation(lexer);

            token.type = TOKEN_EOL;
            token.line = eolLine;

            return token;
        }

        token.line = lexer->line;
        break;
    }

    // slash can start a comment, so it is checked later
    if (lexer->checkContinuationIndent && c != '/')
    {
        // first real character ends indentation prefix
        lexer->continuationPrefixOpen = false;

        if (validate_continuation_indentation(lexer, &token))
        {
            return token;
        }
    }

    // checks indentation before first token on logical line
    if (!lexer->lineHasToken && !lexer->indentProcessed && lexer->parenDepth == 0 && c != '/')
    {
        lexer->indentPrefixOpen = false;
        lexer->indentProcessed = true;
        lexer->logicalLineIndent = lexer->lineIndent; // remember indentation of current logical line

        // tab cannot be used for indentation
        if (lexer->leadingIndentTab)
        {
            lexer->hasError = true;
            token.type = TOKEN_ERROR;
            return token;
        }

        // real token must be read on the next lexer_next_token call
        if (process_indentation(lexer, &token))
        {
            ungetc(c, lexer->input);
            return token;
        }
    }

    // every normal character starts or continues a logical line, '/' is handled separately because it can start a
    // comment
    if (c != '/')
    {
        lexer->lineHasToken = true;
    }

    // identifier
    if (is_identifier_start(c))
    {
        return read_identifier(lexer, c);
    }

    if (is_digit(c))
    {
        return read_int_literal(lexer, c);
    }

    switch (c)
    {
    case '+':
        token.type = TOKEN_PLUS;
        return token;
    case '-':
        token.type = TOKEN_MINUS;
        return token;

    case '*':
        token.type = TOKEN_STAR;
        return token;
    case '/': {

        // tab cannot be used for indentation before comment
        if (!lexer->lineHasToken && lexer->parenDepth == 0 && lexer->leadingIndentTab)
        {
            lexer->hasError = true;
            token.type = TOKEN_ERROR;
            return token;
        }

        // slash closes indentation prefix, but it can still be a comment
        if (lexer->checkContinuationIndent)
        {
            lexer->continuationPrefixOpen = false;
        }

        int next = fgetc(lexer->input);

        if (next == '/')
        {
            return read_line_comment(lexer);
        }

        if (next == '*')
        {
            return read_block_comment(lexer);
        }

        // real divide token must satisfy continuation indentation
        if (validate_continuation_indentation(lexer, &token))
        {
            return token;
        }

        if (next == EOF)
        {
            lexer->reachedEOF = true;
        }
        else
        {
            ungetc(next, lexer->input);
        }

        // real divide token must also process normal indentation
        if (!lexer->lineHasToken && !lexer->indentProcessed && lexer->parenDepth == 0)
        {
            lexer->indentPrefixOpen = false;
            lexer->indentProcessed = true;
            lexer->logicalLineIndent = lexer->lineIndent;

            if (lexer->leadingIndentTab)
            {
                lexer->hasError = true;
                token.type = TOKEN_ERROR;
                return token;
            }

            if (process_indentation(lexer, &token))
            {
                lexer->pendingDivide = true;
                return token;
            }
        }

        lexer->lineHasToken = true;
        token.type = TOKEN_DIVIDE;

        return token;
    }
    case '=': {
        int next = fgetc(lexer->input);

        if (next == '=')
        {
            token.type = TOKEN_EQUAL;
            return token;
        }

        if (next == '>')
        {
            token.type = TOKEN_ARROW;
            return token;
        }

        if (next == EOF)
        {
            lexer->reachedEOF = true;
        }
        else
        {
            ungetc(next, lexer->input);
        }

        token.type = TOKEN_ASSIGN;
        return token;
    }
    case '<': {
        int next = fgetc(lexer->input);

        if (next == '=')
        {
            token.type = TOKEN_LESS_EQUAL;
            return token;
        }

        if (next == '-')
        {
            token.type = TOKEN_LEFT_ARROW;
            return token;
        }

        if (next == EOF)
        {
            lexer->reachedEOF = true;
        }
        else
        {
            ungetc(next, lexer->input);
        }

        token.type = TOKEN_LESS;
        return token;
    }
    case '>': {
        int next = fgetc(lexer->input);

        if (next == '=')
        {
            token.type = TOKEN_GREATER_EQUAL;
            return token;
        }

        if (next == EOF)
        {
            lexer->reachedEOF = true;
        }
        else
        {
            ungetc(next, lexer->input);
        }

        token.type = TOKEN_GREATER;
        return token;
    }
    case '.': {
        int next = fgetc(lexer->input);

        if (is_digit(next))
        {
            size_t capacity = 16;
            size_t length = 0;

            char *numberText = malloc(capacity);

            if (numberText == NULL)
            {
                lexer->hasError = true;
                return token;
            }

            numberText[0] = '\0';

            ungetc(next, lexer->input);

            return read_double_literal(
                lexer, numberText, length, capacity, '.');
        }

        if (next == EOF)
        {
            lexer->reachedEOF = true;
        }
        else
        {
            ungetc(next, lexer->input);
        }

        token.type = TOKEN_DOT;
        return token;
    }
    case ':':
        token.type = TOKEN_COLON;
        return token;
    case ';':
        token.type = TOKEN_SEMICOLON;
        return token;
    case ',':
        token.type = TOKEN_COMMA;
        return token;
    case '(': {
        lexer->parenDepth++;
        token.type = TOKEN_LEFT_PAREN;
        return token;
    }
    case ')': {
        if (lexer->parenDepth > 0)
        {
            lexer->parenDepth--;
        }

        token.type = TOKEN_RIGHT_PAREN;
        return token;
    }
    case '!': {
        int next = fgetc(lexer->input);

        if (next == '=')
        {
            token.type = TOKEN_NOT_EQUAL;
            return token;
        }

        if (next == EOF)
        {
            lexer->reachedEOF = true;
        }
        else
        {
            ungetc(next, lexer->input);
        }

        token.type = TOKEN_NOT;
        return token;
    }
    case '@': {
        int next = fgetc(lexer->input);

        int array[4] = {'m', 'a', 'i', 'n'};

        for (int i = 0; i < 4; i++)
        {

            if (next == EOF)
            {
                lexer->reachedEOF = true;
                break;
            }

            if (i == 3 && next == array[3])
            {
                next = fgetc(lexer->input);
                {
                    if (next == EOF)
                    {
                        token.type = TOKEN_MAIN;
                        return token;
                    }
                    else if (!is_identifier_char(next))
                    {
                        ungetc(next, lexer->input);
                        token.type = TOKEN_MAIN;
                        return token;
                    }
                    else
                    {
                        lexer->hasError = true;
                        return token;
                    }
                }
            }

            if (next == array[i])
            {
                next = fgetc(lexer->input);
            }
            else
            {
                break;
            }
        }

        break;
    }

    case '"': {
        return read_string_literal(lexer);
    }

    case '&': {

        int next = fgetc(lexer->input);

        if (next == '&')
        {
            token.type = TOKEN_AND;
            return token;
        }

        if (next == EOF)
        {
            lexer->reachedEOF = true;
        }
        else
        {
            ungetc(next, lexer->input);
        }

        lexer->hasError = true;
        return token;
    }

    case '|': {

        int next = fgetc(lexer->input);

        if (next == '|')
        {
            token.type = TOKEN_OR;
            return token;
        }

        if (next == EOF)
        {
            lexer->reachedEOF = true;
        }
        else
        {
            ungetc(next, lexer->input);
        }

        lexer->hasError = true;
        return token;
    }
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