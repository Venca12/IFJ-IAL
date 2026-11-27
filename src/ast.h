/**
 * @file ast.h
 * @brief Abstract syntax tree – what the parser passes on (semantic analysis, code generation)
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

#ifndef AST_H
#define AST_H

#include "precedence_operator.h"
#include "symtable.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

// AI-assisted code: Claude Opus 5.5 (Anthropic), 2026-09 (first version) (extensions);
// later modified by hand
// Prompt (reconstructed, exact wording not recovered): navrh datovych struktur AST, ktere parser
// preda semantice a generatoru, vcetne rozsireni FUNEXP, BOOLTHEN, CONTROL a LAMBDAS

/** Kind of a node. Expression nodes (binary and unary operations) are to be added by precedence analysis. */
typedef enum AstKind
{
    AST_PROGRAM, ///< program: function definitions in source order
    AST_FN_DEF,  ///< def name(params)[: type] = body
    AST_PARAM,   ///< formal parameter  name: type  (also a lambda parameter)
    AST_TYPE,    ///< type: Int, Double, String, Unit, [BOOLTHEN] Boolean, [LAMBDAS] (T1, T2) => R
    AST_BLOCK,   ///< indented block of statements (never empty)

    // statements – a block may also contain an AST_CALL or any expression (an expression statement)
    AST_VAR_DEF, ///< val/var name[: type] = right-hand side
    AST_ASSIGN,  ///< name = right-hand side
    AST_RETURN,  ///< return [right-hand side]
    AST_IF,      ///< if cond then body [else body] – a statement, [CONTROL] also an expression
    AST_WHILE,   ///< while cond do body
    AST_FOR,     ///< [CONTROL] for i <- lower to|until upper [by step] {if guard} do body

    AST_CALL,   ///< name(args) – a statement or a whole right-hand side, [FUNEXP] also inside expressions
    AST_LAMBDA, ///< [LAMBDAS] (params) => body

    // expression leaves
    AST_ID,         ///< variable (also a function name used as a value – [LAMBDAS])
    AST_INT_LIT,    ///< 42, -5 (a minus before a number is part of the value)
    AST_DOUBLE_LIT, ///< 2.5
    AST_STRING_LIT, ///< "text"
    AST_UNIT_LIT,   ///< ()
    AST_BOOL_LIT,   ///< [BOOLTHEN] true, false

    AST_EXPR_RAW, ///< expression from the FAKE precedence analysis (token text only) – the real one builds a tree

    // precedence
    AST_UNARY,
    AST_BINARY
} AstKind;

/** Node of the abstract syntax tree – see struct AstNode below. */
typedef struct AstNode AstNode;

/** Dynamic array of nodes (parameters, arguments, statements of a block, functions of a program, loop guards …). */
typedef struct AstList
{
    AstNode **items; ///< the items; NULL until the first ast_list_push()
    size_t count;    ///< number of items
    size_t cap;      ///< allocated capacity (count <= cap)
} AstList;

/**
 * Node of the abstract syntax tree. Which union member is valid is given by kind (fnDef for AST_FN_DEF, call for
 * AST_CALL …); the members share the same memory, so never access a member that belongs to another kind.
 */
struct AstNode
{
    AstKind kind;  ///< kind of the node – selects the valid union member
    unsigned line; ///< line in the source (for semantic error messages)
    union {
        struct
        {
            AstList fns;              ///< AST_FN_DEF nodes
            Symtable *globalSymtable; ///< global symtable, contains all function names
        } program;                    ///< AST_PROGRAM
        struct
        {
            char *name;              ///< function name
            AstList params;          ///< AST_PARAM nodes
            AstNode *retType;        ///< AST_TYPE, NULL = return type omitted (inferred by semantic analysis)
            AstNode *body;           ///< AST_BLOCK, or the value of a one-line body (expression, call, [CONTROL] if …)
            bool isMain;             ///< annotated with \@main
            Symtable *localSymtable; ///< table for one-line body
        } fnDef;                     ///< AST_FN_DEF
        struct
        {
            char *name;    ///< parameter name
            AstNode *type; ///< AST_TYPE – a parameter always has a type
        } param;           ///< AST_PARAM
        struct
        {
            DataType base;  ///< base type
            AstList params; ///< [LAMBDAS] TYPE_FUNC only: parameter types (AST_TYPE nodes), may be empty
            AstNode *ret;   ///< [LAMBDAS] TYPE_FUNC only: result type (AST_TYPE), otherwise NULL
        } type;             ///< AST_TYPE
        struct
        {
            AstList stmts;           ///< statements in source order
            Symtable *localSymtable; ///< local symbol table
        } block;                     ///< AST_BLOCK
        struct
        {
            char *name;    ///< variable name
            bool isVar;    ///< true = var (mutable), false = val
            AstNode *type; ///< AST_TYPE, NULL = omitted
            AstNode *init; ///< value; [LAMBDAS] also an AST_BLOCK for  val x =⏎ block  (value = last statement)
        } varDef;          ///< AST_VAR_DEF
        struct
        {
            char *name;     ///< target variable
            AstNode *value; ///< value, like varDef.init
        } assign;           ///< AST_ASSIGN
        struct
        {
            AstNode *value; ///< returned value, NULL = bare return
        } ret;              ///< AST_RETURN
        struct
        {
            AstNode *cond;       ///< condition
            AstNode *thenBranch; ///< AST_BLOCK, [CONTROL] or a one-line body (expression, assignment, return …)
            AstNode *elseBranch; ///< like thenBranch; [BOOLTHEN] NULL = no else, AST_IF = else if
        } ifStmt;                ///< AST_IF
        struct
        {
            AstNode *cond; ///< condition
            AstNode *body; ///< AST_BLOCK, [CONTROL] or a one-line body
        } whileStmt;       ///< AST_WHILE
        struct
        {
            char *var;               ///< control variable (new, immutable, of type Int)
            AstNode *from;           ///< lower bound
            AstNode *to;             ///< upper bound
            bool inclusive;          ///< true = to (the upper bound is included), false = until
            AstNode *step;           ///< by step, NULL = no step (1)
            AstList guards;          ///< guard conditions (if …) in source order, may be empty
            AstNode *body;           ///< AST_BLOCK or a one-line body
            Symtable *localSymtable; ///< table for one-line body
        } forStmt;                   ///< [CONTROL] AST_FOR
        struct
        {
            char *name;   ///< function name
            AstList args; ///< in the base terms (AST_ID, literals), [FUNEXP] arbitrary expressions
        } call;           ///< AST_CALL
        struct
        {
            AstList params; ///< AST_PARAM nodes
            AstNode *body;  ///< expression, or AST_BLOCK
        } lambda;           ///< [LAMBDAS] AST_LAMBDA
        struct
        {
            char *name; ///< identifier
        } id;           ///< AST_ID
        struct
        {
            long long value; ///< value
        } intLit;            ///< AST_INT_LIT
        struct
        {
            double value; ///< value
        } doubleLit;      ///< AST_DOUBLE_LIT
        struct
        {
            char *value; ///< text without quotes, escape sequences already decoded
        } stringLit;     ///< AST_STRING_LIT
        struct
        {
            bool value; ///< value
        } boolLit;      ///< [BOOLTHEN] AST_BOOL_LIT
        struct
        {
            char *text; ///< token text of the expression, e.g. "a + b"
        } exprRaw;      ///< AST_EXPR_RAW
        struct
        {
            PrecOp operator; // +, *, ==, &&,...
            AstNode *lNode;
            AstNode *rNode;
            DataType retType;
        } binaryOp;
        struct
        {
            PrecOp operator; // - or !
            AstNode *expr;   // negated expression
            DataType retType;
        } unaryOp;
    };
    AstNode *allocNext; ///< internal: registry of all nodes for ast_free_all()
};

AstNode *ast_new(AstKind kind, unsigned line);
AstNode *ast_program(unsigned line);
AstNode *ast_fn_def(const char *name, bool isMain, unsigned line);
AstNode *ast_param(const char *name, AstNode *type, unsigned line);
AstNode *ast_type(DataType base, unsigned line);
AstNode *ast_block(unsigned line);
AstNode *ast_var_def(const char *name, bool isVar, AstNode *type, AstNode *init, unsigned line);
AstNode *ast_assign(const char *name, AstNode *value, unsigned line);
AstNode *ast_return(AstNode *value, unsigned line);
AstNode *ast_if(AstNode *cond, AstNode *thenBranch, AstNode *elseBranch, unsigned line);
AstNode *ast_while(AstNode *cond, AstNode *body, unsigned line);
AstNode *ast_for(const char *var, unsigned line);
AstNode *ast_call(const char *name, unsigned line);
AstNode *ast_lambda(unsigned line);
AstNode *ast_id(const char *name, unsigned line);
AstNode *ast_int_lit(long long value, unsigned line);
AstNode *ast_double_lit(double value, unsigned line);
AstNode *ast_string_lit(const char *value, unsigned line);
AstNode *ast_unit_lit(unsigned line);
AstNode *ast_bool_lit(bool value, unsigned line);
AstNode *ast_expr_raw(const char *text, unsigned line);
AstNode *ast_binary(PrecOp operator, AstNode * left, AstNode *right, unsigned line);
AstNode *ast_unary(PrecOp operator, AstNode * expr, unsigned line);
void ast_list_push(AstList *list, AstNode *node);
void ast_free_all(void);
bool ast_ends_with_block(const AstNode *node);
const char *data_type_name(DataType type);
void ast_print_type(FILE *out, const AstNode *type);
void ast_print_double(FILE *out, double value);
void ast_print_string(FILE *out, const char *s);
void ast_print_tree(FILE *out, const AstNode *node);
void ast_print_sexpr(FILE *out, const AstNode *node);

#endif
