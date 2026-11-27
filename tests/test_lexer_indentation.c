/**
 * @file test_lexer_indentation.c
 * @brief Tests for indentation handling
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor zakladni testy INDENT a DEDENT tokenu lexeru"

#include "lexer.h"
#include <assert.h>
#include <stdio.h>

static int test_tokens(const char *input, const TokenType expected[], int count, const char *name)
{
    FILE *file = tmpfile();
    assert(file != NULL);

    fputs(input, file);
    rewind(file);

    Lexer lexer;
    lexer_init(&lexer, file);

    for (int i = 0; i < count; i++)
    {
        Token token = lexer_next_token(&lexer);

        if (token.type != expected[i])
        {
            printf("FAIL: %s\n", name);
            token_free(&token);
            fclose(file);
            return 1;
        }

        token_free(&token);
    }

    fclose(file);
    return 0;
}

int main(void)
{
    int failed = 0;

    TokenType oneIndent[] = {TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_INDENT, TOKEN_NUMBER_INT, TOKEN_DEDENT, TOKEN_EOF};

    failed += test_tokens("1\n  2", oneIndent, 6, "single indent");

    TokenType sameIndent[] = {TOKEN_NUMBER_INT, TOKEN_EOL,        TOKEN_INDENT, TOKEN_NUMBER_INT,
                              TOKEN_EOL,        TOKEN_NUMBER_INT, TOKEN_DEDENT, TOKEN_EOF};

    failed += test_tokens("1\n  2\n  3", sameIndent, 8, "same block indentation");

    TokenType nestedIndent[] = {TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_INDENT, TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_INDENT,
                                TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_DEDENT, TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_DEDENT,
                                TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("1\n  2\n    3\n  4\n5", nestedIndent, 14, "nested indentation");

    TokenType multipleDedents[] = {TOKEN_NUMBER_INT, TOKEN_EOL,    TOKEN_INDENT,     TOKEN_NUMBER_INT,
                                   TOKEN_EOL,        TOKEN_INDENT, TOKEN_NUMBER_INT, TOKEN_EOL,
                                   TOKEN_DEDENT,     TOKEN_DEDENT, TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("1\n  2\n    3\n4", multipleDedents, 12, "multiple dedents");

    TokenType blankLine[] = {TOKEN_NUMBER_INT, TOKEN_EOL,        TOKEN_INDENT, TOKEN_NUMBER_INT,
                             TOKEN_EOL,        TOKEN_NUMBER_INT, TOKEN_DEDENT, TOKEN_EOF};

    failed += test_tokens("1\n  2\n\n        \n  3", blankLine, 8, "blank lines do not change indentation");

    TokenType commentLine[] = {TOKEN_NUMBER_INT, TOKEN_EOL,        TOKEN_INDENT, TOKEN_NUMBER_INT,
                               TOKEN_EOL,        TOKEN_NUMBER_INT, TOKEN_DEDENT, TOKEN_EOF};

    failed +=
        test_tokens("1\n  2\n        // comment\n  3", commentLine, 8, "comment-only line does not change indentation");

    TokenType invalidIndent[] = {TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_INDENT, TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_ERROR};

    failed += test_tokens("1\n    2\n  3", invalidIndent, 6, "dedent to unknown indentation");

    TokenType tabIndent[] = {TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_ERROR};

    failed += test_tokens("1\n\t2", tabIndent, 3, "tab cannot be used for indentation");

    // AI-assisted code
    // Prompt: "Zkontroluj, jestli TOKEN_DIVIDE spravne zpracuje INDENT a DEDENT, kdyz je / prvni skutecny token na
    // radku, a pridej na to testy"

    TokenType divideIndent[] = {TOKEN_NUMBER_INT, TOKEN_EOL,    TOKEN_INDENT, TOKEN_DIVIDE,
                                TOKEN_NUMBER_INT, TOKEN_DEDENT, TOKEN_EOF};

    failed += test_tokens("1\n  /2", divideIndent, 7, "divide as first token creates indent");

    TokenType divideDedent[] = {TOKEN_NUMBER_INT, TOKEN_EOL,    TOKEN_INDENT,     TOKEN_NUMBER_INT, TOKEN_EOL,
                                TOKEN_DEDENT,     TOKEN_DIVIDE, TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("1\n  2\n/3", divideDedent, 9, "divide as first token creates dedent");

    TokenType divideMultipleDedents[] = {TOKEN_NUMBER_INT, TOKEN_EOL,    TOKEN_INDENT,     TOKEN_NUMBER_INT,
                                         TOKEN_EOL,        TOKEN_INDENT, TOKEN_NUMBER_INT, TOKEN_EOL,
                                         TOKEN_DEDENT,     TOKEN_DEDENT, TOKEN_DIVIDE,     TOKEN_NUMBER_INT,
                                         TOKEN_EOF};

    failed += test_tokens("1\n  2\n    3\n/4", divideMultipleDedents, 13, "divide after multiple dedents");

    // AI-assisted code
    // Prompt: "Pridej testy continuation indentation uvnitr zavorek"

    TokenType validContinuation[] = {TOKEN_LEFT_PAREN, TOKEN_NUMBER_INT,  TOKEN_PLUS,
                                     TOKEN_NUMBER_INT, TOKEN_RIGHT_PAREN, TOKEN_EOF};

    failed += test_tokens("(1\n  +2)", validContinuation, 6, "valid indentation inside parentheses");

    TokenType invalidContinuation[] = {TOKEN_LEFT_PAREN, TOKEN_NUMBER_INT, TOKEN_ERROR};

    failed += test_tokens("(1\n+2)", invalidContinuation, 3, "missing indentation inside parentheses");

    TokenType deeperThanLogicalLine[] = {TOKEN_INDENT,     TOKEN_LEFT_PAREN,  TOKEN_NUMBER_INT, TOKEN_PLUS,
                                         TOKEN_NUMBER_INT, TOKEN_RIGHT_PAREN, TOKEN_DEDENT,     TOKEN_EOF};

    failed += test_tokens("  (1\n    +2)", deeperThanLogicalLine, 8, "continuation deeper than logical line");

    TokenType sameAsLogicalLine[] = {TOKEN_INDENT, TOKEN_LEFT_PAREN, TOKEN_NUMBER_INT, TOKEN_ERROR};

    failed += test_tokens("  (1\n  +2)", sameAsLogicalLine, 4, "continuation same as logical line");

    TokenType tabContinuation[] = {TOKEN_LEFT_PAREN, TOKEN_NUMBER_INT, TOKEN_ERROR};

    failed += test_tokens("(1\n\t+2)", tabContinuation, 3, "tab inside continuation indentation");

    if (failed == 0)
    {
        printf("Indentation tests passed\n");
        return 0;
    }

    printf("%d indentation tests failed\n", failed);
    return 1;
}