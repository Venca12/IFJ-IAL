/**
 * @file test_semantic_lambda_nested_type.c
 * @brief Tests for nested function result types in lambdas
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro vnorene funkcni typy navratovych hodnot lambda funkci."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *function_type(DataType paramType, DataType resultType)
{
    AstNode *type = ast_type(TYPE_FUNC, 1);
    ast_list_push(&type->type.params, ast_type(paramType, 1));
    type->type.ret = ast_type(resultType, 1);
    return type;
}

static AstNode *outer_type(void)
{
    AstNode *type = ast_type(TYPE_FUNC, 1);
    ast_list_push(&type->type.params, ast_type(TYPE_INT, 1));
    type->type.ret = function_type(TYPE_INT, TYPE_INT);
    return type;
}

static AstNode *inner_lambda(int kind)
{
    AstNode *lambda = ast_lambda(1);
    DataType param = TYPE_INT;

    if (kind == 1)
    {
        param = TYPE_STRING;
    }

    ast_list_push(&lambda->lambda.params, ast_param("y", ast_type(param, 1), 1));

    if (kind == 2)
    {
        lambda->lambda.body = ast_string_lit("wrong", 1);
    }
    else if (kind == 3)
    {
        lambda->lambda.body = ast_double_lit(2.0, 1);
    }
    else
    {
        lambda->lambda.body = ast_int_lit(3, 1);
    }

    return lambda;
}

static int run_case(const char *name, int kind, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFn = ast_fn_def("main", true, 1);

    mainFn->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFn->fnDef.body = ast_block(1);

    AstNode *outer = ast_lambda(1);

    ast_list_push(&outer->lambda.params, ast_param("x", ast_type(TYPE_INT, 1), 1));

    if (kind == 4 || kind == 5)
    {
        AstNode *fn = ast_fn_def("makeInner", false, 1);

        fn->fnDef.retType = function_type(kind == 4 ? TYPE_INT : TYPE_STRING, TYPE_INT);
        fn->fnDef.body = inner_lambda(kind == 4 ? 0 : 1);

        ast_list_push(&program->program.fns, fn);

        outer->lambda.body = ast_call("makeInner", 1);
    }
    else if (kind == 6 || kind == 7)
    {
        outer->lambda.body = ast_block(1);

        ast_list_push(&outer->lambda.body->block.stmts, inner_lambda(kind == 6 ? 0 : 2));
    }
    else
    {
        outer->lambda.body = inner_lambda(kind);
    }

    ast_list_push(&mainFn->fnDef.body->block.stmts,
                  ast_var_def("nested", false, outer_type(), outer, 1));

    ast_list_push(&mainFn->fnDef.body->block.stmts, ast_unit_lit(1));
    ast_list_push(&program->program.fns, mainFn);

    int actual = semantic_analyze(program);
    int failed = actual != expected;

    printf("%s %s: expected %d, got %d\n",
           failed ? "FAIL" : "PASS", name, expected, actual);

    if (outer->lambda.body->kind == AST_BLOCK &&
        outer->lambda.body->block.localSymtable != NULL)
    {
        symtable_free(outer->lambda.body->block.localSymtable);
        outer->lambda.body->block.localSymtable = NULL;
    }

    if (mainFn->fnDef.body->block.localSymtable != NULL)
    {
        symtable_free(mainFn->fnDef.body->block.localSymtable);
        mainFn->fnDef.body->block.localSymtable = NULL;
    }

    if (program->program.globalSymtable != NULL)
    {
        symtable_free(program->program.globalSymtable);
        program->program.globalSymtable = NULL;
    }

    ast_free_all();

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += run_case("nested valid", 0, 0);
    failed += run_case("nested wrong parameter", 1, 6);
    failed += run_case("nested wrong return string", 2, 6);
    failed += run_case("nested wrong return double", 3, 6);
    failed += run_case("nested returned from call", 4, 0);
    failed += run_case("nested wrong function call result", 5, 6);
    failed += run_case("nested block valid", 6, 0);
    failed += run_case("nested block wrong return", 7, 6);

    if (failed == 0)
    {
        printf("Semantic lambda nested types tests passed\n");
        return 0;
    }

    printf("%d semantic lambda nested type tests failed\n", failed);

    return 1;
}