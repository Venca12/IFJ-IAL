/**
 * @file codegen.h
 * @brief Interface for code generator part of IFJ26 compiler
 * Project: Compiler IFJ26
 *
 * @author Bartolomej Pechacek <240191>
 */

#ifndef IFJ_IAL_CODEGEN_H
#define IFJ_IAL_CODEGEN_H

#include "ast.h"

/**
 * @brief Generates function label and prepares local variables (parameters).
 * @param func Function definition node
 */
void gen_function_header(const AstNode* func);

/**
 * @brief Generates function call code. Evaluates possible expressions in parameters, before passing them on stack.
 * @param call Function call node
 */
void gen_function_call(const AstNode* call);

void gen_eval_expr(const AstNode* expr);

/**
 * @brief Changes certain characters to IFJcode compatible escape sequences.
 * @param lit String to base output on.
 * @return New dynamic string with modified characters, NULL if passed string was empty. Up to caller to free it.
 */
char* gen_string_lit(const char* lit);
#endif // IFJ_IAL_CODEGEN_H
