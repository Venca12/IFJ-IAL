/**
 * @file main.c
 * @brief Compiler enty point
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

#include "lexer.h"
#include "parser.h"
#include "ast.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv){
    Lexer lexer;
    lexer_init(&lexer, stdin);
    AstNode *ast;
    int error = parser_parse(&lexer, &ast);
    if (error != 0)
    {
        ast_free_all();
        return error;
    }

    if (argc > 1 && strcmp(argv[1], "--ast") == 0)
    {
        ast_print_tree(stderr, ast);
    }

    //pridat gramatiku

    ast_free_all();
}