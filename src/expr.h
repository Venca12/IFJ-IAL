/**
* @file expr.c
* @brief parsing of expressions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */


#ifndef EXPR_H
#define EXPR_H

#include "../src/parser.h"
#include "../src/expr_stack.h"
#include "precedence_table.h"

AstNode *expr_parse(Parser *p);
/**
 *
 * @brief get stack element containing generated node from input token
 */
StackElem *get_stack_elem(Parser* p, const ExprStack* stack, Token token);
StackElem* reduce_expr(ExprStack* stack, Parser *p);
#endif // EXPR_H

// dostanu expr, projde precedenckou od < do >, kdyz se narazi na > tak se zkontroluje pravidlo a vytvori se node pro expr strom co budu delat.
// Kdyz narazim na volani funkce tak asi zavolam parser?)

// u parametru funkci neni nikde v symtable poznacene ze to je parametr -> parametry funkci budou zahrnuty do symtable bloku definice funkce