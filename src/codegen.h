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
 * @brief Entry point to code generator.
 * @param tree Program node of AST
 * @param table Global symbol table (containing function names)
 */
void gen_start(const AstNode* tree, Symtable* table);

void gen_loop_over_program(const AstNode* tree, LinkedList* tableList, size_t* continueCounter, bool* tempFrameActive);

/**
 * @brief Generates function label and prepares local variables (parameters).
 * @param func Function definition node
 * @param tempFrameActive Whether a temporary frame has been used before function call and should be saved
 */
void gen_function_header(const AstNode* func, bool tempFrameActive);

void gen_function_body(const AstNode* func, LinkedList* tableList, bool tempFrameActive, size_t* continueCounter);

/**
 * @brief Generates function call code. Evaluates possible expressions in parameters, before passing them on stack. Expects
 * functions return values on stack. Checks whether function is built-in or user defined.
 * @param call Function call node
 * @param tableList Linked list of all active symbol tables - contains global table at the end
 * @param continueCounter Global counter of how many CONTINUE labels have been generated
 * @param tempFrameActive Whether a temporary frame has been used before function call and should be saved
 */
void gen_function_call(const AstNode* call, LinkedList* tableList, size_t* continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for returning from function, cleans local frame, possibly restores previous temporary frame.
 * @param tempFrameActive If a temporary frame has been used prior to function call, and should be restored
 */
void gen_function_end(bool tempFrameActive);

void gen_defvar(const AstNode* varDef, LinkedList* tableList, size_t indentCounter);

void gen_eval_expr(const AstNode* expr);

/**
 * @brief Changes certain characters to IFJcode compatible escape sequences.
 * @param lit String to base output on.
 * @return New dynamic string with modified characters, NULL if passed string was empty. Up to caller to free it.
 */
char* gen_string_lit(const char* lit);

void gen_builtin_funcs(const AstNode *call, size_t* continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for ord(value, index) built-in function. Exits with error 5 if ord() has been called with
 * incorrect number of arguments.
 * @param call Node in AST of type AST_CALL
 * @param continueCounter Counter to secure "continue" labels never overlap
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be saved.
 */
void gen_ord(const AstNode* call, size_t* continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for chr(code) built-in function. Exits with error 5 if chr() has been called with
 * incorrect number of arguments.
 * @param call Node in AST of type AST_CALL
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be saved.
 */
void gen_chr(const AstNode* call, bool tempFrameActive);

/**
 * @brief Generates code for print(value) built-in function. Exits with error 5 if print() has been called with
 * incorrect number of arguments.
 * @param call Node in AST of type AST_CALL
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be saved.
 */
void gen_print(const AstNode* call, size_t* continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for toStr(value) built-in function. Exits with error 5 if toStr() has been called with
 * incorrect number of arguments.
 * @param call Node in AST of type AST_CALL
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be saved.
 */
void gen_tostr(const AstNode* call, size_t* continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for toInt(value) built-in function. Exits with error 5 if toInt() has been called with
 * incorrect number of arguments.
 * @param call Node in AST of type AST_CALL
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be saved.
 */
void gen_toint(const AstNode* call, size_t* continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for subStr(value, start, end) built-in function. Exits with error 5 if subStr() has been called with
 * incorrect number of arguments. Runtime exit 40 when incorrect values for start and/or end are passed.
 * @param call Node in AST of type AST_CALL
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be saved.
 */
void gen_substr(const AstNode* call, size_t* continueCounter, bool tempFrameActive);

/**
 * @brief Generates code shared between all gen_readtype functions.
 * @param call Node in AST of type AST_CALL
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * @param type Which variable type to read. Supported are int, string, float and bool
 * @param defaultValue Value to return if read fails. Has to correspond to selected type.
 */
void gen_readvalue(const AstNode *call, size_t *continueCounter, bool tempFrameActive, const char* type, const char* defaultValue);

/**
 * @brief Generates code for readInt() built-in function. Exits with error 5 if readInt() has been called with
 * incorrect number of arguments.
 * @param call Node in AST of type AST_CALL
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be saved.
 */
void gen_readint(const AstNode* call, size_t* continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for readLine() built-in function. Exits with error 5 if readLine() has been called with
 * incorrect number of arguments.
 * @param call Node in AST of type AST_CALL
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be saved.
 */
void gen_readline(const AstNode* call, size_t* continueCounter, bool tempFrameActive);

void gen_strlength(const AstNode* call, bool tempFrameActive);

/**
 * @brief Generates code for readLine() built-in function. Exits with error 5 if readLine() has been called with
 * incorrect number of arguments.
 * @param call Node in AST of type AST_CALL
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be saved.
 */
void gen_readdouble(const AstNode* call, size_t* continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for readLine() built-in function. Exits with error 5 if readLine() has been called with
 * incorrect number of arguments.
 * @param call Node in AST of type AST_CALL
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be saved.
 */
void gen_readboolean(const AstNode* call, size_t* continueCounter, bool tempFrameActive);

#endif // IFJ_IAL_CODEGEN_H