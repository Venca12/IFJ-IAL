/**
 * @file ast.c
 * @brief Abstract syntax tree: node constructors and the cleanup registry
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

#include "ast.h"

#include <stdlib.h>
#include <string.h>

static AstNode *allNodes = NULL;

/** Out of memory: message to stderr and exit 99. */
static void out_of_memory(void)
{
    fputs("interni chyba: dosla pamet\n", stderr);
    exit(99);
}

/** Copy of a string, NULL -> NULL. */
static char *copy_string(const char *s)
{
    if (s == NULL)
    {
        return NULL;
    }
    size_t size = strlen(s) + 1;
    char *copy = malloc(size);
    if (copy == NULL)
    {
        out_of_memory();
    }
    memcpy(copy, s, size);
    return copy;
}

/** New zeroed node, added to the node registry for ast_free_all(). */
AstNode *ast_new(AstKind kind, unsigned line)
{
    AstNode *node = calloc(1, sizeof(AstNode));
    if (node == NULL)
    {
        out_of_memory();
    }
    node->kind = kind;
    node->line = line;
    node->allocNext = allNodes;
    allNodes = node;
    return node;
}

/** AST_PROGRAM, functions are added by the parser. */
AstNode *ast_program(unsigned line)
{
    return ast_new(AST_PROGRAM, line);
}

/** AST_FN_DEF, name is copied; params, type and body are set by the parser. */
AstNode *ast_fn_def(const char *name, bool isMain, unsigned line)
{
    AstNode *node = ast_new(AST_FN_DEF, line);
    node->fnDef.name = copy_string(name);
    node->fnDef.isMain = isMain;
    return node;
}

/** AST_PARAM: name (copied) and type. */
AstNode *ast_param(const char *name, AstNode *type, unsigned line)
{
    AstNode *node = ast_new(AST_PARAM, line);
    node->param.name = copy_string(name);
    node->param.type = type;
    return node;
}

/** AST_TYPE with base type; TYPE_FUNC also gets params and ret. */
AstNode *ast_type(DataType base, unsigned line)
{
    AstNode *node = ast_new(AST_TYPE, line);
    node->type.base = base;
    return node;
}

/** AST_BLOCK, statements are added by the parser. */
AstNode *ast_block(unsigned line)
{
    return ast_new(AST_BLOCK, line);
}

/** AST_VAR_DEF: val/var name [: type] = init. */
AstNode *ast_var_def(const char *name, bool isVar, AstNode *type, AstNode *init, unsigned line)
{
    AstNode *node = ast_new(AST_VAR_DEF, line);
    node->varDef.name = copy_string(name);
    node->varDef.isVar = isVar;
    node->varDef.type = type;
    node->varDef.init = init;
    return node;
}

/** AST_ASSIGN: name = value. */
AstNode *ast_assign(const char *name, AstNode *value, unsigned line)
{
    AstNode *node = ast_new(AST_ASSIGN, line);
    node->assign.name = copy_string(name);
    node->assign.value = value;
    return node;
}

/** AST_RETURN, value NULL = bare return. */
AstNode *ast_return(AstNode *value, unsigned line)
{
    AstNode *node = ast_new(AST_RETURN, line);
    node->ret.value = value;
    return node;
}

/** AST_IF, elseBranch NULL = no else, AST_IF = else if. */
AstNode *ast_if(AstNode *cond, AstNode *thenBranch, AstNode *elseBranch, unsigned line)
{
    AstNode *node = ast_new(AST_IF, line);
    node->ifStmt.cond = cond;
    node->ifStmt.thenBranch = thenBranch;
    node->ifStmt.elseBranch = elseBranch;
    return node;
}

/** AST_WHILE: while cond do body. */
AstNode *ast_while(AstNode *cond, AstNode *body, unsigned line)
{
    AstNode *node = ast_new(AST_WHILE, line);
    node->whileStmt.cond = cond;
    node->whileStmt.body = body;
    return node;
}

/** AST_FOR with control variable, inclusive (to) by default; rest is set by the parser. */
AstNode *ast_for(const char *var, unsigned line)
{
    AstNode *node = ast_new(AST_FOR, line);
    node->forStmt.var = copy_string(var);
    node->forStmt.inclusive = true;
    return node;
}

/** AST_CALL, arguments are added by the parser. */
AstNode *ast_call(const char *name, unsigned line)
{
    AstNode *node = ast_new(AST_CALL, line);
    node->call.name = copy_string(name);
    return node;
}

/** AST_LAMBDA, params and body are set by the parser. */
AstNode *ast_lambda(unsigned line)
{
    return ast_new(AST_LAMBDA, line);
}

/** AST_ID: variable or function name (copied). */
AstNode *ast_id(const char *name, unsigned line)
{
    AstNode *node = ast_new(AST_ID, line);
    node->id.name = copy_string(name);
    return node;
}

/** AST_INT_LIT. */
AstNode *ast_int_lit(long long value, unsigned line)
{
    AstNode *node = ast_new(AST_INT_LIT, line);
    node->intLit.value = value;
    return node;
}

/** AST_DOUBLE_LIT. */
AstNode *ast_double_lit(double value, unsigned line)
{
    AstNode *node = ast_new(AST_DOUBLE_LIT, line);
    node->doubleLit.value = value;
    return node;
}

/** AST_STRING_LIT, NULL -> empty string. */
AstNode *ast_string_lit(const char *value, unsigned line)
{
    AstNode *node = ast_new(AST_STRING_LIT, line);
    node->stringLit.value = copy_string(value != NULL ? value : "");
    return node;
}

/** AST_UNIT_LIT: () */
AstNode *ast_unit_lit(unsigned line)
{
    return ast_new(AST_UNIT_LIT, line);
}

/** AST_BOOL_LIT: true or false. */
AstNode *ast_bool_lit(bool value, unsigned line)
{
    AstNode *node = ast_new(AST_BOOL_LIT, line);
    node->boolLit.value = value;
    return node;
}

/** AST_EXPR_RAW: raw expression text (from the former fake precedence analysis). */
AstNode *ast_expr_raw(const char *text, unsigned line)
{
    AstNode *node = ast_new(AST_EXPR_RAW, line);
    node->exprRaw.text = copy_string(text != NULL ? text : "");
    return node;
}

/** AST_BINARY: left operator right. */
AstNode *ast_binary(PrecOp operator, AstNode *left, AstNode *right, unsigned line)
{
    AstNode *node = ast_new(AST_BINARY, line);
    node->binaryOp.lNode = left;
    node->binaryOp.rNode = right;
    node->binaryOp.operator = operator;
    return node;
}

/** AST_UNARY: operator (- or !) and operand. */
AstNode *ast_unary(PrecOp operator, AstNode *expr, unsigned line)
{
    AstNode *node = ast_new(AST_UNARY, line);
    node->unaryOp.expr = expr;
    node->unaryOp.operator = operator;
    return node;
}

/** Appends a node to the list, capacity doubles (4, 8, 16 ...). */
void ast_list_push(AstList *list, AstNode *node)
{
    if (list->count == list->cap)
    {
        size_t newCap = list->cap == 0 ? 4 : list->cap * 2;
        AstNode **items = realloc(list->items, newCap * sizeof *items);
        if (items == NULL)
        {
            out_of_memory();
        }
        list->items = items;
        list->cap = newCap;
    }
    list->items[list->count] = node;
    list->count++;
}

/** Frees all nodes with their strings and lists at once (the tree lives until codegen ends). */
void ast_free_all(void)
{
    AstNode *node = allNodes;
    while (node != NULL)
    {
        AstNode *next = node->allocNext;
        switch (node->kind)
        {
        case AST_PROGRAM:
            free(node->program.fns.items);
            break;
        case AST_FN_DEF:
            free(node->fnDef.name);
            free(node->fnDef.params.items);
            break;
        case AST_PARAM:
            free(node->param.name);
            break;
        case AST_TYPE:
            free(node->type.params.items);
            break;
        case AST_BLOCK:
            free(node->block.stmts.items);
            break;
        case AST_VAR_DEF:
            free(node->varDef.name);
            break;
        case AST_ASSIGN:
            free(node->assign.name);
            break;
        case AST_FOR:
            free(node->forStmt.var);
            free(node->forStmt.guards.items);
            break;
        case AST_CALL:
            free(node->call.name);
            free(node->call.args.items);
            break;
        case AST_LAMBDA:
            free(node->lambda.params.items);
            break;
        case AST_ID:
            free(node->id.name);
            break;
        case AST_STRING_LIT:
            free(node->stringLit.value);
            break;
        case AST_EXPR_RAW:
            free(node->exprRaw.text);
            break;
        default:
            break;
        }
        free(node);
        node = next;
    }
    allNodes = NULL;
}

/** Node ends with an indented block -> no EOL follows it (rules 10, 40). */
bool ast_ends_with_block(const AstNode *node)
{
    if (node == NULL)
    {
        return false;
    }
    switch (node->kind)
    {
    case AST_BLOCK:
        return true;
    case AST_IF:
        if (node->ifStmt.elseBranch != NULL)
        {
            return ast_ends_with_block(node->ifStmt.elseBranch);
        }
        else
        {
            return ast_ends_with_block(node->ifStmt.thenBranch);
        }
    case AST_WHILE:
        return ast_ends_with_block(node->whileStmt.body);
    case AST_FOR:
        return ast_ends_with_block(node->forStmt.body);
    case AST_LAMBDA:
        return ast_ends_with_block(node->lambda.body);
    case AST_VAR_DEF:
        return ast_ends_with_block(node->varDef.init);
    case AST_ASSIGN:
        return ast_ends_with_block(node->assign.value);
    case AST_RETURN:
        return ast_ends_with_block(node->ret.value);
    default:
        return false;
    }
}