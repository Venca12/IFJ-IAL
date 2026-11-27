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
#include "linked_list.h"
#include "stdint.h"
#include "symtable.h"

/**
 * @brief Entry point to code generator.
 * @param tree Program node of AST
 * @param table Global symbol table (containing function names)
 * @return Error value or 0
 */
int gen_start(const AstNode *tree, Symtable *table);

/**
 * @brief Iterates over all functions definitions in program node, calls functions to generate code
 * @param program AST_PROGRAM node containing list of defined functions
 * @param tableList Linked list of symbol tables
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param ifCounter Global counter of IF labels generated
 * @param tempFrameActive Whether or not to save temporary frame that has been used prior to function call
 * @return Error value or 0
 */
int gen_loop_over_program(const AstNode *program, LinkedList *tableList, size_t *continueCounter, size_t *ifCounter,
                          size_t *whileCounter, bool *tempFrameActive);

/**
 * @brief Generates function label and prepares local variables (parameters).
 * @param func Function definition node
 * @param tempFrameActive Whether a temporary frame has been used before function call and should be saved
 * @return Error value or 0
 */
int gen_function_header(const AstNode *func, bool tempFrameActive);

int gen_define_all_variables(const AstNode *body, LinkedList *tableList, Symtable **definedVars,
                             size_t *continueCounter);

void gen_free_first_list(LinkedList **tableList);

void gen_free_table_from_list(LinkedList *tableList);

int gen_statement_or_block(AstNode *node, LinkedList *tableList, size_t *continueCounter, size_t *ifCounter,
                           size_t *whileCounter, DataType retType, bool isInLoop);

/**
 * @brief Generates code for full body of a single function.
 * @param func Function definition AST node
 * @param tableList Linked list of symbol tables
 * @param tempFrameActive Whether or not user has used temporary frame and needs it to be saved
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param ifCounter Global counter of IF labels generated
 * @param whileCounter Global counter of WHILE labels generated
 * @return Error value or 0
 */
int gen_function_body(const AstNode *func, LinkedList *tableList, bool tempFrameActive, size_t *continueCounter,
                      size_t *ifCounter, size_t *whileCounter);

/**
 * @brief Generates function call code. Evaluates possible expressions in parameters, before passing them on stack.
 * Expects functions return values on stack. Checks whether function is built-in or user defined.
 * @param call Function call node
 * @param tableList Linked list of all active symbol tables - contains global table at the end
 * @param continueCounter Global counter of how many CONTINUE labels have been generated
 * @param tempFrameActive Whether a temporary frame has been used before function call and should be saved
 * @return Error value or 0
 */
int gen_function_call(const AstNode *call, LinkedList *tableList, size_t *continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for returning from function, cleans local frame, possibly restores previous temporary frame.
 * @param tempFrameActive If a temporary frame has been used prior to function call, and should be restored
 */
void gen_function_end(bool tempFrameActive);

/**
 * @brief Generates code for if statement, complete with recursion, one-line or block support, else-if chaining.
 * @param ifNode AST if node
 * @param tableList Linked list of all active symbol tables - contains global table at the end
 * @param continueCounter Global counter of how many CONTINUE labels have been generated
 * @param ifCounter Global counter of how many IF labels have been generated
 * @param retType Return type of function this if is in, used to convert int->double if needed
 * @return Error value or 0
 */
int gen_if(const AstNode *ifNode, LinkedList *tableList, size_t *continueCounter, size_t *ifCounter,
           size_t *whileCounter, DataType retType);

/**
 * @brief Generates code for condition evaluation, leaves bool result on stack
 * @param condition Condition AST node - expression, variable, literal
 * @param tableList Linked list of all active symbol tables - contains global table at the end
 * @param continueCounter Global counter of how many CONTINUE labels have been generated
 * @return Error value or 0
 */
int gen_condition(AstNode *condition, LinkedList *tableList, size_t *continueCounter);

int gen_while(AstNode *whileNode, LinkedList *tableList, size_t *continueCounter, size_t *ifCounter,
              size_t *whileCounter, DataType retType);

int gen_for(AstNode *forNode, LinkedList *tableList, size_t *continueCounter, size_t *ifCounter, size_t *whileCounter,
            DataType retType);

int gen_return(AstNode *ret, DataType retType, LinkedList *tableList, size_t *continueCounter, bool tempFrameActive);

/**
 * @brief Generates code to define a local variable, or, if called from a loop, prevents redefinition
 * @param varDef AST_VAR_DEF node
 * @param tableList Linked list of all active symbol tables - contains global table at the end
 * @param retType Type returned by the function this was called in
 * @param continueCounter Counts "continue" labels generated
 * @param ifCounter Global counter of how many IF labels have been generated
 * @param whileCounter Global counter of how many WHILE labels have been generated
 * @param isInLoop Whether this function was called from inside a loop
 * @return Error value or 0
 */
int gen_defvar(const AstNode *varDef, LinkedList *tableList, DataType retType, size_t *continueCounter,
               size_t *ifCounter, size_t *whileCounter, bool isInLoop);

int gen_assign(const AstNode *assign, LinkedList *tableList, DataType retType, size_t *continueCounter,
               size_t *ifCounter, size_t *whileCounter);

int gen_var_rhs(const AstNode *rhs, LinkedList *tableList, DataType defType, DataType funcRetType, char *name,
                size_t indentCounter, size_t *continueCounter, size_t *ifCounter, size_t *whileCounter);

int gen_eval_expr(const AstNode *node, LinkedList *tableList, size_t *continueCounter /*, DataType targetType*/);

/**
 * Generates code for performing single operation on values saved on stack
 * @param operator Node in expression subtree
 * @param retType Operations return type (int, double, string..)
 * @param tableList List of active symbol tables
 * @return Error value or 0
 */
int gen_stack_operation(const AstNode *operator, DataType retType, LinkedList *tableList);

/**
 * @brief Checks whether a node is of type int or returns int.
 * @param node Node to check type of
 * @param tableList List of active symbol tables to search in
 * @param isInt Effective return value
 * @return Error value or 0
 */
int gen_is_node_type_int(const AstNode *node, LinkedList *tableList, bool *isInt);

/**
 * @brief Generates concatenate instruction, expects its operands on stack, returns value on stack.
 */
void gen_concatenate_instruction(void);

/**
 * @brief Tries to find return type of a function.
 * @param name Function name
 * @param tableList List of active symbol tables to search in - uses only global symtable
 * @param retType Effective return value
 * @return Error value or 0
 */
int gen_find_function_ret_type(const char *name, LinkedList *tableList, DataType *retType);

/**
 * @brief Tries to find type of a variable.
 * @param name Variable name
 * @param tableList List of active symbol tables to search in
 * @param type Effective return value
 * @return Error value or 0
 */
int gen_find_variable_type(const char *name, LinkedList *tableList, DataType *type);

/**
 * @brief Tries to find in which indentation was a variable defined
 * @param name Variable name to find
 * @param tableList List of currently active symbol tables
 * @param indentCounter Effective return value if variable was found - most inner indentation level in case of shadowing
 * @return Error value or 0
 */
int gen_find_variable_indentation(const char *name, LinkedList *tableList, size_t *indentCounter);

/**
 * @brief Changes certain characters to IFJcode compatible escape sequences.
 * @param lit String to base output on.
 * @param error Stores possible error return code here
 * @return New dynamic string with modified characters, NULL if passed string was empty. Up to caller to free it.
 */
char *gen_string_lit(const char *lit, int *error);

/**
 * @brief Calls for generation of built-in functions.
 * @param continueCounter Counter to secure "continue" labels never overlap
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_builtin_funcs(size_t *continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for ord(value, index) built-in function. Exits with error 5 if ord() has been called with
 * incorrect number of arguments.
 * @param continueCounter Counter to secure "continue" labels never overlap
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_ord(size_t *continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for chr(code) built-in function. Exits with error 5 if chr() has been called with
 * incorrect number of arguments.
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_chr(bool tempFrameActive);

/**
 * @brief Generates code for print(value) built-in function. Exits with error 5 if print() has been called with
 * incorrect number of arguments.
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_print(size_t *continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for toStr(value) built-in function. Exits with error 5 if toStr() has been called with
 * incorrect number of arguments.
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_tostr(size_t *continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for toInt(value) built-in function. Exits with error 5 if toInt() has been called with
 * incorrect number of arguments.
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_toint(size_t *continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for subStr(value, start, end) built-in function. Exits with error 5 if subStr() has been called
 * with incorrect number of arguments. Runtime exit 40 when incorrect values for start and/or end are passed.
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_substr(size_t *continueCounter, bool tempFrameActive);

/**
 * @brief Generates code shared between all gen_readtype functions.
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * @param type Which variable type to read. Supported are int, string, float and bool
 * @param defaultValue Value to return if read fails. Has to correspond to selected type.
 * @param name Function label name to jump to on call
 */
void gen_readvalue(size_t *continueCounter, bool tempFrameActive, const char *type, const char *defaultValue,
                   const char *name);

/**
 * @brief Generates code for readInt() built-in function. Exits with error 5 if readInt() has been called with
 * incorrect number of arguments.
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_readint(size_t *continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for readLine() built-in function. Exits with error 5 if readLine() has been called with
 * incorrect number of arguments.
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_readline(size_t *continueCounter, bool tempFrameActive);

/**
 * Generates code for strLength() built-in function.
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_strlength(bool tempFrameActive);

/**
 * @brief Generates code for readDouble() built-in function. Exits with error 5 if readDouble() has been called with
 * incorrect number of arguments.
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_readdouble(size_t *continueCounter, bool tempFrameActive);

/**
 * @brief Generates code for readBoolean() built-in function. Exits with error 5 if readBoolean() has been called with
 * incorrect number of arguments.
 * @param continueCounter Global counter of CONTINUE labels generated
 * @param tempFrameActive Bool whether temporary frame has been in use prior to calling this function.
 * When set to false, new TF will be created (overwriting old one). Set to true, if the old temporary frame should be
 * saved.
 */
void gen_readboolean(size_t *continueCounter, bool tempFrameActive);

#endif // IFJ_IAL_CODEGEN_H