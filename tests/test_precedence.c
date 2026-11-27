/**
 * @file test_precedence.c
 * @brief test for parsing of expressions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#include "../src/ast.h"
#include "../src/lexer.h"
#include "../src/parser.h"
#include <stdio.h>

int main(void)
{
    printf("main start\n");
    FILE *stream = fopen("../tests/test.txt", "r");

    Lexer lexer;
    lexer_init(&lexer, stream);
    AstNode *ast;
    int error = parser_parse(&lexer, &ast);

    if (error != 0)
    {
        ast_free_all();
        return error;
    }
    ast_print_tree(stderr, ast);
    ast_free_all();
    fclose(stream);
    return 0;
}