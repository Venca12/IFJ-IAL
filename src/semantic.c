/**
 * @file semantic.c
 * @brief Semantic analysis over the AST: scopes, definitions, calls and the rules of @main (without types yet)
 * Project: Compiler IFJ26
 *
 * @author David Vencalek (xvencad00)
 */

// AI-assisted code: Claude Opus 5.5 (Anthropic), 2026-11-19, written for the trial submission.
// Prompt: "muzes nam vygenerovat symtable na to pokusne odezdani?" … "no ale generaci te sesmantiky"
//
// Uses the symbol table (symtable.c) and the list of scopes (linked_list.c) of the team unchanged.
// Scopes: the head of ctx->scopes is the innermost scope. A function shares one scope with its top-level block
// (a parameter cannot be redefined there, as on slide 40 of the demo); every other block opens a new one.
// Not done yet: types of expressions and variables (error 6 in expressions, assignments, calls), inferred return types.

#include "semantic.h"

#include "linked_list.h"

#include <stdio.h>
#include <string.h>

/**
 * @brief State of the analysis – passed to all functions instead of global variables.
 */
typedef struct
{
    Symtable *functions; ///< global table: built-in and user functions
    LinkedList *scopes;  ///< local tables, head = innermost scope
    AstNode *currentFn;  ///< AST_FN_DEF whose body is being checked
    int lambdaBarrier;   ///< > 0 inside a lambda: scopes with position below it are not visible (no closures)
    int mainCount;       ///< number of functions annotated with @main
} SemContext;

/**
 * @brief Built-in function: name and number of parameters.
 */
typedef struct
{
    const char *name;
    int numOfParams;
} BuiltIn;

static const BuiltIn builtIns[] = {
    {"print", 1}, {"readLine", 0},  {"readInt", 0}, {"readDouble", 0}, {"readBoolean", 0}, {"toStr", 1},
    {"toInt", 1}, {"strLength", 1}, {"subStr", 3},  {"ord", 2},        {"chr", 1},
};

static int check_node(SemContext *ctx, AstNode *node);

/**
 * @brief Reports a semantic error on stderr.
 * @param code error code
 * @param line line in the source
 * @param msg  description
 * @param name identifier the error is about, may be NULL
 * @return @p code, so that a caller can write  return sem_error(...);
 */
static int sem_error(int code, int line, const char *msg, const char *name)
{
    fprintf(stderr, "radek %d: chyba %d: %s%s%s\n", line, code, msg, name != NULL ? ": " : "",
            name != NULL ? name : "");
    return code;
}

/**
 * @brief Opens a new scope (an empty table at the head of the list of scopes).
 * @param ctx context
 */
static void open_scope(SemContext *ctx)
{
    list_prepend(&ctx->scopes, symtable_new());
}

/**
 * @brief Closes the innermost scope and frees its table.
 * @param ctx context
 */
static void close_scope(SemContext *ctx)
{
    symtable_free((Symtable *)ctx->scopes->head->data);
    list_delete_first(&ctx->scopes);
}

/**
 * @brief Looks a variable up from the innermost scope outwards; inside a lambda only the scopes of the lambda.
 * @param ctx  context
 * @param name variable name
 * @return the entry, or NULL
 */
static SymtableMember *find_variable(SemContext *ctx, char *name)
{
    for (ListEntry *entry = ctx->scopes->head; entry != NULL; entry = entry->next)
    {
        if (ctx->lambdaBarrier > 0 && entry->position < ctx->lambdaBarrier)
            return NULL; // a lambda does not see local variables of the enclosing function
        SymtableMember *member = symtable_get_member((Symtable *)entry->data, name);
        if (member != NULL)
            return member;
    }
    return NULL;
}

/**
 * @brief Defines a variable or a parameter in the innermost scope.
 * @param ctx          context
 * @param name         variable name
 * @param isModifiable true for var, false for val, parameters and the control variable of for
 * @param type         AST_TYPE node, or NULL when the type is omitted
 * @param line         line for the error message
 * @return 0, or 4 when the name is already defined in the same scope
 */
static int define_variable(SemContext *ctx, char *name, bool isModifiable, const AstNode *type, int line)
{
    // the head entry is passed directly, symtable_add_member() may replace the table when it grows
    Symtable **scope = (Symtable **)&ctx->scopes->head->data;
    if (symtable_get_member(*scope, name) != NULL)
        return sem_error(4, line, "redefinice promenne", name);

    SymtableMember member;
    memset(&member, 0, sizeof member);
    member.id = name;
    member.dataType = type != NULL ? type->type.base : TYPE_NONE;
    member.var.expectedDataType = member.dataType;
    member.var.isModifiable = isModifiable;
    symtable_add_member(scope, member);
    return 0;
}

/**
 * @brief Adds a function to the global table.
 * @param ctx         context
 * @param name        function name
 * @param numOfParams number of parameters
 * @param returnType  explicit return type, TYPE_NONE when omitted
 * @param isBuiltIn   built-in function
 */
static void define_function(SemContext *ctx, char *name, int numOfParams, DataType returnType, bool isBuiltIn)
{
    SymtableMember member;
    memset(&member, 0, sizeof member);
    member.id = name;
    member.dataType = returnType;
    member.func.returnType = returnType;
    member.func.expectedReturnType = returnType;
    member.func.numOfParams = numOfParams;
    member.func.isDefined = true;
    member.func.isBuiltIn = isBuiltIn;
    symtable_add_member(&ctx->functions, member);
}

/**
 * @brief Checks the statements of a block in the current scope (without opening a new one).
 * @param ctx   context
 * @param block AST_BLOCK node
 * @return 0, or the error code
 */
static int check_statements(SemContext *ctx, AstNode *block)
{
    for (size_t i = 0; i < block->block.stmts.count; i++)
    {
        int error = check_node(ctx, block->block.stmts.items[i]);
        if (error != 0)
            return error;
    }
    return 0;
}

/**
 * @brief Checks a body that shares the current scope: the statements of a block, or a one-line body.
 * @param ctx  context
 * @param body AST_BLOCK, or an expression or a statement
 * @return 0, or the error code
 */
static int check_body_in_scope(SemContext *ctx, AstNode *body)
{
    if (body != NULL && body->kind == AST_BLOCK)
        return check_statements(ctx, body);
    return check_node(ctx, body);
}

/**
 * @brief Checks a list of nodes (arguments, guards).
 * @param ctx  context
 * @param list list of nodes
 * @return 0, or the error code
 */
static int check_list(SemContext *ctx, AstList *list)
{
    for (size_t i = 0; i < list->count; i++)
    {
        int error = check_node(ctx, list->items[i]);
        if (error != 0)
            return error;
    }
    return 0;
}

/**
 * @brief Checks a call: the callee exists, the number of arguments matches, direct recursion has a return type.
 * @param ctx  context
 * @param call AST_CALL node
 * @return 0, or the error code
 */
static int check_call(SemContext *ctx, AstNode *call)
{
    int error = check_list(ctx, &call->call.args);
    if (error != 0)
        return error;

    // a local variable of a function type ([LAMBDAS]) hides a function of the same name
    if (find_variable(ctx, call->call.name) != NULL)
        return 0; // the number of arguments needs the function type – not checked yet

    SymtableMember *function = symtable_get_member(ctx->functions, call->call.name);
    if (function == NULL)
        return sem_error(3, call->line, "volani nedefinovane funkce", call->call.name);
    if ((size_t)function->func.numOfParams != call->call.args.count)
        return sem_error(5, call->line, "spatny pocet argumentu", call->call.name);
    if (ctx->currentFn != NULL && ctx->currentFn->fnDef.retType == NULL &&
        strcmp(ctx->currentFn->fnDef.name, call->call.name) == 0)
        return sem_error(6, call->line, "rekurzivni funkce musi mit uvedeny navratovy typ", call->call.name);
    return 0;
}

/**
 * @brief Checks a lambda: its own scope with the parameters, no access to local variables of the enclosing function.
 * @param ctx    context
 * @param lambda AST_LAMBDA node
 * @return 0, or the error code
 */
static int check_lambda(SemContext *ctx, AstNode *lambda)
{
    int savedBarrier = ctx->lambdaBarrier;
    open_scope(ctx);
    ctx->lambdaBarrier = ctx->scopes->head->position;

    int error = 0;
    for (size_t i = 0; i < lambda->lambda.params.count && error == 0; i++)
    {
        AstNode *param = lambda->lambda.params.items[i];
        error = define_variable(ctx, param->param.name, false, param->param.type, param->line);
    }
    if (error == 0)
        error = check_body_in_scope(ctx, lambda->lambda.body);

    close_scope(ctx);
    ctx->lambdaBarrier = savedBarrier;
    return error;
}

/**
 * @brief Checks a return statement.
 * @param ctx context
 * @param ret AST_RETURN node
 * @return 0, or the error code
 */
static int check_return(SemContext *ctx, AstNode *ret)
{
    if (ctx->lambdaBarrier > 0)
        return sem_error(10, ret->line, "return v tele lambda funkce", NULL);
    const AstNode *retType = ctx->currentFn->fnDef.retType;
    if (retType == NULL)
        return sem_error(6, ret->line, "funkce s return musi mit uvedeny navratovy typ", ctx->currentFn->fnDef.name);
    if (ret->ret.value == NULL && retType->type.base != TYPE_UNIT)
        return sem_error(6, ret->line, "samotny return jen ve funkci typu Unit", ctx->currentFn->fnDef.name);
    return ret->ret.value != NULL ? check_node(ctx, ret->ret.value) : 0;
}

/**
 * @brief Checks a for loop: bounds, step (a literal 0 is error 10), then guards and body in the scope of the control
 * variable.
 * @param ctx  context
 * @param loop AST_FOR node
 * @return 0, or the error code
 */
static int check_for(SemContext *ctx, AstNode *loop)
{
    int error = check_node(ctx, loop->forStmt.from);
    if (error == 0)
        error = check_node(ctx, loop->forStmt.to);
    if (error == 0 && loop->forStmt.step != NULL)
    {
        const AstNode *step = loop->forStmt.step;
        if (step->kind == AST_INT_LIT && step->intLit.value == 0)
            return sem_error(10, step->line, "nulovy krok cyklu for", NULL);
        error = check_node(ctx, loop->forStmt.step);
    }
    if (error != 0)
        return error;

    open_scope(ctx);
    error = define_variable(ctx, loop->forStmt.var, false, NULL, loop->line);
    if (error == 0)
        error = check_list(ctx, &loop->forStmt.guards);
    if (error == 0)
        error = check_body_in_scope(ctx, loop->forStmt.body);
    close_scope(ctx);
    return error;
}

/**
 * @brief Checks one node of a function body: a statement, a block or an expression.
 * @param ctx  context
 * @param node node, NULL is ignored
 * @return 0, or the error code
 */
static int check_node(SemContext *ctx, AstNode *node)
{
    if (node == NULL)
        return 0;

    int error = 0;
    SymtableMember *variable;
    switch (node->kind)
    {
    case AST_BLOCK: // a nested block (branch, loop body, right-hand side of val) has its own scope
        open_scope(ctx);
        error = check_statements(ctx, node);
        close_scope(ctx);
        return error;

    case AST_VAR_DEF:
        error = check_node(ctx, node->varDef.init); // the value first: the new variable is not visible in it
        if (error != 0)
            return error;
        return define_variable(ctx, node->varDef.name, node->varDef.isVar, node->varDef.type, node->line);

    case AST_ASSIGN:
        variable = find_variable(ctx, node->assign.name);
        if (variable == NULL)
            return sem_error(3, node->line, "prirazeni do nedefinovane promenne", node->assign.name);
        if (!variable->var.isModifiable)
            return sem_error(7, node->line, "prirazeni do val nebo parametru", node->assign.name);
        return check_node(ctx, node->assign.value);

    case AST_RETURN:
        return check_return(ctx, node);

    case AST_IF:
        error = check_node(ctx, node->ifStmt.cond);
        if (error == 0)
            error = check_node(ctx, node->ifStmt.thenBranch);
        if (error == 0)
            error = check_node(ctx, node->ifStmt.elseBranch);
        return error;

    case AST_WHILE:
        error = check_node(ctx, node->whileStmt.cond);
        return error != 0 ? error : check_node(ctx, node->whileStmt.body);

    case AST_FOR:
        return check_for(ctx, node);

    case AST_CALL:
        return check_call(ctx, node);

    case AST_LAMBDA:
        return check_lambda(ctx, node);

    case AST_ID:
        if (find_variable(ctx, node->id.name) == NULL && symtable_get_member(ctx->functions, node->id.name) == NULL)
            return sem_error(3, node->line, "pouziti nedefinovane promenne", node->id.name);
        return 0;

    case AST_BINARY:
        error = check_node(ctx, node->binaryOp.lNode);
        return error != 0 ? error : check_node(ctx, node->binaryOp.rNode);

    case AST_UNARY:
        return check_node(ctx, node->unaryOp.expr);

    default: // literals, AST_EXPR_RAW (only text, nothing to check)
        return 0;
    }
}

/**
 * @brief First pass: built-in functions and signatures of all user functions, rules of @main.
 * @param ctx     context
 * @param program AST_PROGRAM node
 * @return 0, or the error code
 */
static int collect_functions(SemContext *ctx, AstNode *program)
{
    for (size_t i = 0; i < sizeof builtIns / sizeof builtIns[0]; i++)
        define_function(ctx, (char *)builtIns[i].name, builtIns[i].numOfParams, TYPE_NONE, true);

    for (size_t i = 0; i < program->program.fns.count; i++)
    {
        AstNode *fn = program->program.fns.items[i];
        if (symtable_get_member(ctx->functions, fn->fnDef.name) != NULL)
            return sem_error(4, fn->line, "redefinice funkce", fn->fnDef.name);

        const AstNode *retType = fn->fnDef.retType;
        if (fn->fnDef.isMain)
        {
            ctx->mainCount++;
            if (ctx->mainCount > 1)
                return sem_error(4, fn->line, "vice funkci s anotaci @main", fn->fnDef.name);
            if (fn->fnDef.params.count > 0)
                return sem_error(5, fn->line, "funkce @main nesmi mit parametry", fn->fnDef.name);
            if (retType != NULL && retType->type.base != TYPE_UNIT)
                return sem_error(6, fn->line, "funkce @main musi vracet Unit", fn->fnDef.name);
        }
        define_function(ctx, fn->fnDef.name, (int)fn->fnDef.params.count,
                        retType != NULL ? retType->type.base : TYPE_NONE, false);
    }
    if (ctx->mainCount == 0)
        return sem_error(3, program->line, "chybi funkce s anotaci @main", NULL);
    return 0;
}

/**
 * @brief Second pass: one function – parameters and the top-level block share one scope.
 * @param ctx context
 * @param fn  AST_FN_DEF node
 * @return 0, or the error code
 */
static int check_function(SemContext *ctx, AstNode *fn)
{
    ctx->currentFn = fn;
    open_scope(ctx);
    int error = 0;
    for (size_t i = 0; i < fn->fnDef.params.count && error == 0; i++)
    {
        AstNode *param = fn->fnDef.params.items[i];
        error = define_variable(ctx, param->param.name, false, param->param.type, param->line);
    }
    if (error == 0)
        error = check_body_in_scope(ctx, fn->fnDef.body);
    close_scope(ctx);
    ctx->currentFn = NULL;
    return error;
}

int semantic_analyze(AstNode *program, Symtable **functionsOut)
{
    SemContext ctx = {symtable_new(), list_create_empty(), NULL, 0, 0};

    int error = collect_functions(&ctx, program);
    for (size_t i = 0; i < program->program.fns.count && error == 0; i++)
        error = check_function(&ctx, program->program.fns.items[i]);

    while (ctx.scopes->head != NULL) // after an error, scopes of the unfinished function are still open
        close_scope(&ctx);
    list_delete_all(&ctx.scopes);

    if (functionsOut != NULL && error == 0)
        *functionsOut = ctx.functions;
    else
        symtable_free(ctx.functions);
    return error;
}
