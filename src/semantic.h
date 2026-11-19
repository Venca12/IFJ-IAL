/**
 * @file semantic.h
 * @brief Semantic analysis over the AST: scopes, definitions, calls and the rules of @main (without types yet)
 * Project: Compiler IFJ26
 *
 * @author David Vencalek (xvencad00)
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symtable.h"

/**
 * @brief Checks the program and fills the global table of functions.
 *
 * First pass: built-in functions and the signatures of all user functions go to the global table, so a function can
 * be called before its definition. Second pass: bodies with a scope (symbol table) per block.
 * Detected errors: 3 (undefined variable or function, missing @main), 4 (redefinition, more @main functions),
 * 5 (wrong number of arguments, @main with parameters), 6 (@main not returning Unit, return without an explicit return
 * type, bare return outside Unit, direct recursion without a return type), 7 (assignment to val or parameter),
 * 10 (return in a lambda, step 0 in for). Types of expressions are not checked yet.
 * @param program           AST_PROGRAM node from parser_parse()
 * @param[out] functionsOut the global table of functions for the code generator; NULL = free it here
 * @return 0, or the error code of the first error found (a message goes to stderr)
 */
int semantic_analyze(AstNode *program, Symtable **functionsOut);

#endif // SEMANTIC_H
