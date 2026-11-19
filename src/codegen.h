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
#include "symtable.h"
#include "linked_list.h"
/**
 * @brief Generates function label and prepares local variables (parameters).
 * @param func Function definition node
 */
void gen_function_header(const AstNode* func);

/**
 * @brief Generates function call code. Evaluates possible expressions in parameters, before passing them on stack. Expects
 * functions return values on stack. Checks whether function is built-in or user defined.
 * @param call Function call node
 * @param table Global symbol table
 */
void gen_function_call(const AstNode* call, Symtable* table);

/**
 * @brief Generates code for returning from function, cleans local frame, possibly restores previous temporary frame.
 * @param tempFrameActive If a temporary frame has been used prior to function call, and should be restored
 */
void gen_function_end(bool tempFrameActive);

void gen_eval_expr(const AstNode* expr);

/**
 * @brief Changes certain characters to IFJcode compatible escape sequences.
 * @param lit String to base output on.
 * @return New dynamic string with modified characters, NULL if passed string was empty. Up to caller to free it.
 */
char* gen_string_lit(const char* lit);

void gen_builtin_funcs(const AstNode *call);

/**
 * @brief Generates code for ord(value, index) built-in function. Exits with error 5 if ord() has been called with
 * incorrect number of arguments.
 * @param call Node in AST of type AST_CALL
 * @param list List of symbol tables - probably not needed
 * @param continueCounter Counter to secure "continue" labels never overlap
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be saved.
 */
void gen_ord(const AstNode* call, const LinkedList* list, size_t* continueCounter, bool tempFrameActive);

void gen_chr(const AstNode* call, bool tempFrameActive);

void gen_print(const AstNode* call, size_t* continueCounter, bool tempFrameActive);

void gen_tostr(const AstNode* call, size_t* continueCounter, bool tempFrameActive);

void gen_toint(const AstNode* call);

void gen_substr(const AstNode* call);

void gen_readint(const AstNode* call);

void gen_readline(const AstNode* call);

void gen_strlength(const AstNode* call);

void gen_readdouble(const AstNode* call);



#endif // IFJ_IAL_CODEGEN_H
