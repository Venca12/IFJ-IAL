/**
 * @file test_lexer_logical_lines.c
 * @brief Tests for logical line endings
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor zakladni testy logickych koncu radku IFJ26."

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

    // printf("PASS: %s\n", name);

    fclose(file);
    return 0;
}

int main(void)
{
    int failed = 0;

    TokenType normalLine[] = {TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("1\n2", normalLine, 4, "normal logical line");

    TokenType blankLines[] = {TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("1\n\n   \n\n2", blankLines, 4, "blank lines are ignored");

    TokenType parentheses[] = {TOKEN_LEFT_PAREN, TOKEN_NUMBER_INT,  TOKEN_PLUS,
                               TOKEN_NUMBER_INT, TOKEN_RIGHT_PAREN, TOKEN_EOF};

    failed += test_tokens("(1\n  +2)", parentheses, 6, "newline inside parentheses");

    TokenType nestedParentheses[] = {TOKEN_LEFT_PAREN,  TOKEN_LEFT_PAREN,  TOKEN_NUMBER_INT, TOKEN_PLUS,
                                     TOKEN_NUMBER_INT,  TOKEN_RIGHT_PAREN, TOKEN_STAR,       TOKEN_NUMBER_INT,
                                     TOKEN_RIGHT_PAREN, TOKEN_EOF};

    failed += test_tokens("((1\n  +2)\n  *3)", nestedParentheses, 10, "newlines inside nested parentheses");

    TokenType multilineString[] = {TOKEN_STRING, TOKEN_EOL, TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("\"\"\"a\nb\"\"\"\n1", multilineString, 4, "newline inside multiline String");

    TokenType commentOnlyLine[] = {TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("// comment\n1", commentOnlyLine, 2, "comment-only line is ignored");

    TokenType lineCommentAfterToken[] = {TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("1// comment\n2", lineCommentAfterToken, 4, "line comment ends logical line");

    TokenType blockWithoutNewline[] = {TOKEN_NUMBER_INT, TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("1/* comment */2", blockWithoutNewline, 3, "single-line block comment is whitespace");

    TokenType multilineBlock[] = {TOKEN_NUMBER_INT, TOKEN_EOL, TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("1/* first\nsecond */\n2", multilineBlock, 4, "multiline block comment ends logical line");

    TokenType commentOnlyBlock[] = {TOKEN_NUMBER_INT, TOKEN_EOF};

    failed += test_tokens("/* first\nsecond */\n1", commentOnlyBlock, 2, "comment-only block line is ignored");

    TokenType blockInsideParentheses[] = {TOKEN_LEFT_PAREN, TOKEN_NUMBER_INT,  TOKEN_PLUS,
                                          TOKEN_NUMBER_INT, TOKEN_RIGHT_PAREN, TOKEN_EOF};

    failed += test_tokens("(1/* first\nsecond */\n  +2)", blockInsideParentheses, 6,
                          "multiline block comment inside parentheses");

    if (failed == 0)
    {
        printf("Logical line tests passed\n");
        return 0;
    }

    printf("%d logical line tests failed\n", failed);
    return 1;
}