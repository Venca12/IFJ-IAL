/**
 * @file expr.c
 * @brief parsing of expressions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#ifndef EXPR_H
#define EXPR_H

#include "../src/expr_stack.h"
#include "../src/parser.h"
#include "precedence_table.h"

AstNode *expr_parse(Parser *p);
/**
 *
 * @brief create stack element containing generated node from input token
 * @param p for checking next incoming token
 * @param stack containing all stack elements
 * @param token to be made into stackElem
 * @return stack element created from token or NULL on error
 */
StackElem *get_stack_elem(Parser *p, const ExprStack *stack, Token token);
/**
 *
 * @param stack containing all stack elements
 * @param p for error messages
 * @return non terminal from inner expression or NULL on error
 */
StackElem *reduce_expr(ExprStack *stack, Parser *p);
#endif // EXPR_H