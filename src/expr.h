/**
* @file expr.c
* @brief parsing of expressions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */


#ifndef EXPR_H
#define EXPR_H

#include "parser.h"
#include "../src/expr_stack.h"
#include "../src/precedence_table.h"
#include "../src/lexer.h"

AstNode *expr_parse(Parser *p);
PrecOp get_prec_operator(Token token);

#endif // EXPR_H

// dostanu expr, projde precedenckou od < do >, kdyz se narazi na > tak se zkontroluje pravidlo a vytvori se node pro expr strom co budu delat.
// Kdyz narazim na volani funkce tak asi zavolam parser?)

// u parametru funkci neni nikde v symtable poznacene ze to je parametr -> parametry funkci budou zahrnuty do symtable bloku definice funkce