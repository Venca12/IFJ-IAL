/**
 * @file ast_print.c
 * @brief Abstract syntax tree printing: S-expression for tests, tree for people, literals and types
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

// AI-assisted code: Claude Opus 5.5 (Anthropic), 2026-09-29 (formerly part of ast.c and token.c); 2026-10-17 moved
//                   here and extended with the nodes of the FUNEXP, BOOLTHEN, CONTROL and LAMBDAS extensions.
// Prompt: "udelal bys mi k tomuhle neco co by mi ten strom dokazalo printnout? pro testy a pro cteni"
//
// A finished tool. The S-expression form is compared by the tests (tests/parser/test_parser.c), the tree is printed
// by ./ifj26 --ast and test_parser -v. When a kind of node is added to ast.h, add it to ast_print_sexpr() (and to the
// tree output if needed), otherwise it is printed as an unknown node.
// Public functions are documented in ast.h, the internal ones here.
// 2026-11-19: added AST_BINARY and AST_UNARY (prompt: "pridas tam jeste test co vypise strom a na oba ty programy?").

#include "ast.h"

#include <string.h>

const char *data_type_name(DataType type)
{
    switch (type)
    {
    case TYPE_INT:
        return "Int";
    case TYPE_DOUBLE:
        return "Double";
    case TYPE_STRING:
        return "String";
    case TYPE_UNIT:
        return "Unit";
    case TYPE_BOOLEAN:
        return "Boolean";
    case TYPE_FUNC:
        return "func";
    case TYPE_ANY:
        return "Any";
    case TYPE_NONE:
        break;
    }
    return "?";
}

void ast_print_type(FILE *out, const AstNode *type)
{
    if (type == NULL || type->kind != AST_TYPE)
    {
        fputs("?", out);
        return;
    }
    if (type->type.base != TYPE_FUNC)
    {
        fputs(data_type_name(type->type.base), out);
        return;
    }
    // (T1, T2) => R – the result may be another function type, printed without parentheses as in the source
    fputc('(', out);
    for (size_t i = 0; i < type->type.params.count; i++)
    {
        if (i > 0)
            fputs(", ", out);
        ast_print_type(out, type->type.params.items[i]);
    }
    fputs(") => ", out);
    ast_print_type(out, type->type.ret);
}

void ast_print_double(FILE *out, double value)
{
    char buf[64];
    snprintf(buf, sizeof buf, "%g", value);
    fputs(buf, out);
    // "%g" prints 2.0 as "2" – in the tests it would look like an Int (inf and nan contain an 'n' and stay as they are)
    if (strpbrk(buf, ".eEn") == NULL)
        fputs(".0", out);
}

void ast_print_string(FILE *out, const char *s)
{
    fputc('"', out);
    for (const unsigned char *c = (const unsigned char *)(s != NULL ? s : ""); *c != '\0'; c++)
    {
        switch (*c)
        {
        case '\\':
            fputs("\\\\", out);
            break;
        case '"':
            fputs("\\\"", out);
            break;
        case '\n':
            fputs("\\n", out);
            break;
        case '\r':
            fputs("\\r", out);
            break;
        case '\t':
            fputs("\\t", out);
            break;
        default:
            if (*c < 0x20 || *c == 0x7F)
                fprintf(out, "\\x%02X", *c);
            else
                fputc(*c, out);
            break;
        }
    }
    fputc('"', out);
}

/**
 * @brief Returns the source text of an operator of AST_BINARY or AST_UNARY.
 * @param op operator
 * @return text of the operator, "?" for an unknown one
 */
static const char *operator_name(PrecOp op)
{
    switch (op)
    {
    case PREC_PLUS:
        return "+";
    case PREC_MINUS:
        return "-";
    case PREC_STAR:
        return "*";
    case PREC_DIVIDE:
        return "/";
    case PREC_LESS:
        return "<";
    case PREC_GREATER:
        return ">";
    case PREC_LESS_EQUAL:
        return "<=";
    case PREC_GREATER_EQUAL:
        return ">=";
    case PREC_EQUAL:
        return "==";
    case PREC_NOT_EQUAL:
        return "!=";
    case PREC_AND:
        return "&&";
    case PREC_OR:
        return "||";
    case PREC_NOT:
        return "!";
    default:
        return "?";
    }
}

/* ------------------------------------------------------------------------------------------------------------
 * S-expression – one line, compared by the tests
 *   (program (def @main f (a:Int) :Unit (block (val x [a + 1]) (call print x))))
 *   (if C THEN)  without else        (for i FROM to|until TO [by STEP] (guard G)… BODY)
 *   (lambda (a:Int) BODY)            f:(Int) => Boolean   parameter of a function type
 * ------------------------------------------------------------------------------------------------------------ */

/**
 * @brief Prints the items of a list as S-expressions, each of them preceded by a space.
 * @param out  output stream
 * @param list list of nodes
 */
static void sexpr_list(FILE *out, const AstList *list)
{
    for (size_t i = 0; i < list->count; i++)
    {
        fputc(' ', out);
        ast_print_sexpr(out, list->items[i]);
    }
}

/**
 * @brief Prints the parameters of a function or a lambda as `(P P …)`.
 * @param out    output stream
 * @param params list of AST_PARAM nodes
 */
static void sexpr_params(FILE *out, const AstList *params)
{
    fputc('(', out);
    for (size_t i = 0; i < params->count; i++)
    {
        if (i > 0)
            fputc(' ', out);
        ast_print_sexpr(out, params->items[i]);
    }
    fputc(')', out);
}

void ast_print_sexpr(FILE *out, const AstNode *node)
{
    if (node == NULL)
    {
        fputs("<NULL>", out);
        return;
    }
    switch (node->kind)
    {
    case AST_PROGRAM:
        fputs("(program", out);
        sexpr_list(out, &node->program.fns);
        fputc(')', out);
        break;
    case AST_FN_DEF:
        fprintf(out, "(def %s%s ", node->fnDef.isMain ? "@main " : "", node->fnDef.name);
        sexpr_params(out, &node->fnDef.params);
        if (node->fnDef.retType != NULL)
        {
            fputs(" :", out);
            ast_print_type(out, node->fnDef.retType);
        }
        fputc(' ', out);
        ast_print_sexpr(out, node->fnDef.body);
        fputc(')', out);
        break;
    case AST_PARAM:
        fprintf(out, "%s:", node->param.name);
        ast_print_type(out, node->param.type);
        break;
    case AST_TYPE:
        ast_print_type(out, node);
        break;
    case AST_BLOCK:
        fputs("(block", out);
        sexpr_list(out, &node->block.stmts);
        fputc(')', out);
        break;
    case AST_VAR_DEF:
        fprintf(out, "(%s %s", node->varDef.isVar ? "var" : "val", node->varDef.name);
        if (node->varDef.type != NULL)
        {
            fputc(':', out);
            ast_print_type(out, node->varDef.type);
        }
        fputc(' ', out);
        ast_print_sexpr(out, node->varDef.init);
        fputc(')', out);
        break;
    case AST_ASSIGN:
        fprintf(out, "(= %s ", node->assign.name);
        ast_print_sexpr(out, node->assign.value);
        fputc(')', out);
        break;
    case AST_RETURN:
        fputs("(return", out);
        if (node->ret.value != NULL)
        {
            fputc(' ', out);
            ast_print_sexpr(out, node->ret.value);
        }
        fputc(')', out);
        break;
    case AST_IF:
        fputs("(if ", out);
        ast_print_sexpr(out, node->ifStmt.cond);
        fputc(' ', out);
        ast_print_sexpr(out, node->ifStmt.thenBranch);
        if (node->ifStmt.elseBranch != NULL)
        {
            fputc(' ', out);
            ast_print_sexpr(out, node->ifStmt.elseBranch);
        }
        fputc(')', out);
        break;
    case AST_WHILE:
        fputs("(while ", out);
        ast_print_sexpr(out, node->whileStmt.cond);
        fputc(' ', out);
        ast_print_sexpr(out, node->whileStmt.body);
        fputc(')', out);
        break;
    case AST_FOR:
        fprintf(out, "(for %s ", node->forStmt.var);
        ast_print_sexpr(out, node->forStmt.from);
        fputs(node->forStmt.inclusive ? " to " : " until ", out);
        ast_print_sexpr(out, node->forStmt.to);
        if (node->forStmt.step != NULL)
        {
            fputs(" by ", out);
            ast_print_sexpr(out, node->forStmt.step);
        }
        for (size_t i = 0; i < node->forStmt.guards.count; i++)
        {
            fputs(" (guard ", out);
            ast_print_sexpr(out, node->forStmt.guards.items[i]);
            fputc(')', out);
        }
        fputc(' ', out);
        ast_print_sexpr(out, node->forStmt.body);
        fputc(')', out);
        break;
    case AST_CALL:
        fprintf(out, "(call %s", node->call.name);
        sexpr_list(out, &node->call.args);
        fputc(')', out);
        break;
    case AST_LAMBDA:
        fputs("(lambda ", out);
        sexpr_params(out, &node->lambda.params);
        fputc(' ', out);
        ast_print_sexpr(out, node->lambda.body);
        fputc(')', out);
        break;
    case AST_ID:
        fputs(node->id.name, out);
        break;
    case AST_INT_LIT:
        fprintf(out, "%lld", node->intLit.value);
        break;
    case AST_DOUBLE_LIT:
        ast_print_double(out, node->doubleLit.value);
        break;
    case AST_STRING_LIT:
        ast_print_string(out, node->stringLit.value);
        break;
    case AST_UNIT_LIT:
        fputs("()", out);
        break;
    case AST_BOOL_LIT:
        fputs(node->boolLit.value ? "true" : "false", out);
        break;
    case AST_EXPR_RAW:
        fprintf(out, "[%s]", node->exprRaw.text);
        break;
    case AST_BINARY: // (+ a 1)
        fprintf(out, "(%s ", operator_name(node->binaryOp.operator));
        ast_print_sexpr(out, node->binaryOp.lNode);
        fputc(' ', out);
        ast_print_sexpr(out, node->binaryOp.rNode);
        fputc(')', out);
        break;
    case AST_UNARY: // (- a), (! a)
        fprintf(out, "(%s ", operator_name(node->unaryOp.operator));
        ast_print_sexpr(out, node->unaryOp.expr);
        fputc(')', out);
        break;
    default:
        fprintf(out, "<neznámý uzel %d>", (int)node->kind);
        break;
    }
}

/* ------------------------------------------------------------------------------------------------------------
 * Tree for people
 *   Program
 *   └─ def max(a: Int, b: Int): Int
 *      └─ Block
 *         └─ if [a > b]
 *            ├─ then: Block …
 * Leaves, expressions and calls with simple arguments are written on their parent's line ("val m = max(3, 7)"),
 * the rest as subtrees.
 * ------------------------------------------------------------------------------------------------------------ */

/**
 * @brief Checks whether a node fits on its parent's line in the tree output.
 *
 * Leaves, types, expressions of the fake analysis, calls with inline arguments, lambdas with an inline body and ifs
 * whose parts are all inline do. NULL does too – it is printed as `<NULL>`, so the error is visible right in the
 * line.
 * @param node node, may be NULL
 * @return true if the node is printed on its parent's line
 */
static bool is_inline(const AstNode *node)
{
    if (node == NULL)
        return true; // printed as <NULL> – so the error is visible right in the line
    switch (node->kind)
    {
    case AST_ID:
    case AST_INT_LIT:
    case AST_DOUBLE_LIT:
    case AST_STRING_LIT:
    case AST_UNIT_LIT:
    case AST_BOOL_LIT:
    case AST_EXPR_RAW:
    case AST_TYPE:
        return true;
    case AST_CALL:
        for (size_t i = 0; i < node->call.args.count; i++)
        {
            if (!is_inline(node->call.args.items[i]))
                return false;
        }
        return true;
    case AST_LAMBDA:
        return is_inline(node->lambda.body);
    case AST_BINARY:
        return is_inline(node->binaryOp.lNode) && is_inline(node->binaryOp.rNode);
    case AST_UNARY:
        return is_inline(node->unaryOp.expr);
    case AST_IF:
        return is_inline(node->ifStmt.cond) && is_inline(node->ifStmt.thenBranch) &&
               (node->ifStmt.elseBranch == NULL || is_inline(node->ifStmt.elseBranch));
    default:
        return false;
    }
}

/**
 * @brief Prints parameters as in the source: `(a: Int, b: String)`.
 * @param out    output stream
 * @param params list of AST_PARAM nodes
 */
static void print_params(FILE *out, const AstList *params)
{
    fputc('(', out);
    for (size_t i = 0; i < params->count; i++)
    {
        const AstNode *param = params->items[i];
        if (i > 0)
            fputs(", ", out);
        if (param != NULL && param->kind == AST_PARAM)
        {
            fprintf(out, "%s: ", param->param.name);
            ast_print_type(out, param->param.type);
        }
        else
        {
            ast_print_sexpr(out, param);
        }
    }
    fputc(')', out);
}

/**
 * @brief Prints a node on one line in a source-like form: `f(a, 1)`, `(a: Int) => …`, `if c then … else …`.
 *
 * Leaves, types and expressions of the fake analysis look the same as in the S-expression output.
 * @param out  output stream
 * @param node node, may be NULL
 */
static void print_inline(FILE *out, const AstNode *node)
{
    if (node == NULL)
    {
        fputs("<NULL>", out);
        return;
    }
    switch (node->kind)
    {
    case AST_CALL:
        fprintf(out, "%s(", node->call.name);
        for (size_t i = 0; i < node->call.args.count; i++)
        {
            if (i > 0)
                fputs(", ", out);
            print_inline(out, node->call.args.items[i]);
        }
        fputc(')', out);
        break;
    case AST_LAMBDA:
        print_params(out, &node->lambda.params);
        fputs(" => ", out);
        print_inline(out, node->lambda.body);
        break;
    case AST_IF:
        fputs("if ", out);
        print_inline(out, node->ifStmt.cond);
        fputs(" then ", out);
        print_inline(out, node->ifStmt.thenBranch);
        if (node->ifStmt.elseBranch != NULL)
        {
            fputs(" else ", out);
            print_inline(out, node->ifStmt.elseBranch);
        }
        break;
    case AST_BINARY: // (a + 1) – parentheses show how the expression was grouped
        fputc('(', out);
        print_inline(out, node->binaryOp.lNode);
        fprintf(out, " %s ", operator_name(node->binaryOp.operator));
        print_inline(out, node->binaryOp.rNode);
        fputc(')', out);
        break;
    case AST_UNARY:
        fputs(operator_name(node->unaryOp.operator), out);
        print_inline(out, node->unaryOp.expr);
        break;
    default:
        ast_print_sexpr(out, node); // leaves, types and [expression] look the same in both formats
        break;
    }
}

/**
 * @brief Prints " value" when the value fits on its parent's line; otherwise prints nothing (it becomes a subtree).
 * @param out   output stream
 * @param value value node, may be NULL
 */
static void print_inline_suffix(FILE *out, const AstNode *value)
{
    if (is_inline(value))
    {
        fputc(' ', out);
        print_inline(out, value);
    }
}

/**
 * @brief Prints the line of a node in the tree output, without the branch prefix and the end of line.
 * @param out  output stream
 * @param node node, not NULL
 */
static void print_header(FILE *out, const AstNode *node)
{
    if (is_inline(node))
    {
        print_inline(out, node); // the whole node fits on the line (a leaf, a call, a one-line if …)
        return;
    }
    switch (node->kind)
    {
    case AST_PROGRAM:
        fputs("Program", out);
        break;
    case AST_FN_DEF:
        fprintf(out, "def %s%s", node->fnDef.isMain ? "@main " : "", node->fnDef.name);
        print_params(out, &node->fnDef.params);
        if (node->fnDef.retType != NULL)
        {
            fputs(": ", out);
            ast_print_type(out, node->fnDef.retType);
        }
        if (is_inline(node->fnDef.body))
        {
            fputs(" =", out);
            print_inline_suffix(out, node->fnDef.body);
        }
        break;
    case AST_PARAM:
        fprintf(out, "%s: ", node->param.name);
        ast_print_type(out, node->param.type);
        break;
    case AST_BLOCK:
        fputs("Block", out);
        break;
    case AST_VAR_DEF:
        fprintf(out, "%s %s", node->varDef.isVar ? "var" : "val", node->varDef.name);
        if (node->varDef.type != NULL)
        {
            fputs(": ", out);
            ast_print_type(out, node->varDef.type);
        }
        fputs(" =", out);
        print_inline_suffix(out, node->varDef.init);
        break;
    case AST_ASSIGN:
        fprintf(out, "%s =", node->assign.name);
        print_inline_suffix(out, node->assign.value);
        break;
    case AST_RETURN:
        fputs("return", out);
        if (node->ret.value != NULL)
            print_inline_suffix(out, node->ret.value);
        break;
    case AST_IF:
        fputs("if", out);
        print_inline_suffix(out, node->ifStmt.cond);
        break;
    case AST_WHILE:
        fputs("while", out);
        print_inline_suffix(out, node->whileStmt.cond);
        break;
    case AST_FOR:
        fprintf(out, "for %s <-", node->forStmt.var);
        print_inline_suffix(out, node->forStmt.from);
        fputs(node->forStmt.inclusive ? " to" : " until", out);
        print_inline_suffix(out, node->forStmt.to);
        if (node->forStmt.step != NULL)
        {
            fputs(" by", out);
            print_inline_suffix(out, node->forStmt.step);
        }
        break;
    case AST_LAMBDA:
        fputs("lambda ", out);
        print_params(out, &node->lambda.params);
        fputs(" =>", out);
        print_inline_suffix(out, node->lambda.body);
        break;
    default:
        print_inline(out, node);
        break;
    }
}

/**
 * @brief Returns the number of subtrees of a node in the tree output (the parts that do not fit on its line).
 * @param node node, not NULL
 * @return number of subtrees; their order is given by child_at()
 */
static size_t child_count(const AstNode *node)
{
    if (is_inline(node))
        return 0;
    switch (node->kind)
    {
    case AST_PROGRAM:
        return node->program.fns.count;
    case AST_BLOCK:
        return node->block.stmts.count;
    case AST_FN_DEF:
        return is_inline(node->fnDef.body) ? 0 : 1;
    case AST_VAR_DEF:
        return is_inline(node->varDef.init) ? 0 : 1;
    case AST_ASSIGN:
        return is_inline(node->assign.value) ? 0 : 1;
    case AST_RETURN:
        return is_inline(node->ret.value) ? 0 : 1;
    case AST_IF:
        return (is_inline(node->ifStmt.cond) ? 0 : 1) + 1 + (node->ifStmt.elseBranch != NULL ? 1 : 0);
    case AST_WHILE:
        return (is_inline(node->whileStmt.cond) ? 0 : 1) + 1;
    case AST_FOR:
        return (is_inline(node->forStmt.from) ? 0 : 1) + (is_inline(node->forStmt.to) ? 0 : 1) +
               (node->forStmt.step != NULL && !is_inline(node->forStmt.step) ? 1 : 0) + node->forStmt.guards.count + 1;
    case AST_CALL:
        return node->call.args.count;
    case AST_LAMBDA:
        return 1;
    default:
        return 0;
    }
}

/**
 * @brief Returns subtree number @p index of a node and its label (cond, then, else, do, from, to, until, by, if).
 * @param node       node, not NULL
 * @param index      index of the subtree, less than child_count(node)
 * @param[out] label label of the subtree, NULL when it has none
 * @return the subtree (may be NULL when the tree is incomplete)
 */
static const AstNode *child_at(const AstNode *node, size_t index, const char **label)
{
    *label = NULL;
    switch (node->kind)
    {
    case AST_PROGRAM:
        return node->program.fns.items[index];
    case AST_BLOCK:
        return node->block.stmts.items[index];
    case AST_FN_DEF:
        return node->fnDef.body;
    case AST_VAR_DEF:
        return node->varDef.init;
    case AST_ASSIGN:
        return node->assign.value;
    case AST_RETURN:
        return node->ret.value;
    case AST_IF:
        if (!is_inline(node->ifStmt.cond))
        {
            if (index == 0)
            {
                *label = "cond";
                return node->ifStmt.cond;
            }
            index--;
        }
        *label = index == 0 ? "then" : "else";
        return index == 0 ? node->ifStmt.thenBranch : node->ifStmt.elseBranch;
    case AST_WHILE:
        if (!is_inline(node->whileStmt.cond))
        {
            if (index == 0)
            {
                *label = "cond";
                return node->whileStmt.cond;
            }
            index--;
        }
        *label = "do";
        return node->whileStmt.body;
    case AST_FOR: {
        const AstNode *parts[3] = {node->forStmt.from, node->forStmt.to, node->forStmt.step};
        const char *labels[3] = {"from", node->forStmt.inclusive ? "to" : "until", "by"};
        for (size_t i = 0; i < 3; i++)
        {
            if (parts[i] == NULL || is_inline(parts[i]))
                continue;
            if (index == 0)
            {
                *label = labels[i];
                return parts[i];
            }
            index--;
        }
        if (index < node->forStmt.guards.count)
        {
            *label = "if";
            return node->forStmt.guards.items[index];
        }
        *label = "do";
        return node->forStmt.body;
    }
    case AST_CALL:
        return node->call.args.items[index];
    case AST_LAMBDA:
        return node->lambda.body;
    default:
        return NULL;
    }
}

/**
 * @brief Prints a node and, recursively, its subtrees with branch prefixes.
 * @param out       output stream
 * @param node      node to print, may be NULL
 * @param prefix    buffer with the prefix of the current depth ("│  " or "   " for every level above)
 * @param prefixLen length of the prefix in the buffer
 * @param prefixCap size of the buffer; a deeper tree is not indented any further
 * @param isLast    the node is the last child of its parent (└─ instead of ├─)
 * @param label     label printed before the node ("then: " …), or NULL
 * @param isRoot    the node is the root – no branch and no indentation
 */
static void print_tree_rec(FILE *out, const AstNode *node, char *prefix, size_t prefixLen, size_t prefixCap,
                           bool isLast, const char *label, bool isRoot)
{
    if (!isRoot)
        fprintf(out, "%s%s", prefix, isLast ? "└─ " : "├─ ");
    if (label != NULL)
        fprintf(out, "%s: ", label);
    if (node == NULL)
    {
        fputs("<NULL>\n", out);
        return;
    }
    print_header(out, node);
    fputc('\n', out);

    size_t count = child_count(node);
    if (count == 0)
        return;

    const char *extension = isRoot ? "" : (isLast ? "   " : "│  ");
    size_t extLen = strlen(extension);
    if (prefixLen + extLen + 1 > prefixCap)
        extLen = 0; // an extremely deep tree – do not indent any further
    memcpy(prefix + prefixLen, extension, extLen);
    prefix[prefixLen + extLen] = '\0';

    for (size_t i = 0; i < count; i++)
    {
        const char *childLabel;
        const AstNode *child = child_at(node, i, &childLabel);
        print_tree_rec(out, child, prefix, prefixLen + extLen, prefixCap, i + 1 == count, childLabel, false);
    }
    prefix[prefixLen] = '\0';
}

void ast_print_tree(FILE *out, const AstNode *node)
{
    char prefix[1024] = "";
    print_tree_rec(out, node, prefix, 0, sizeof prefix, true, NULL, true);
}