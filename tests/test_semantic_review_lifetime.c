/**
 * @file test_semantic_review_lifetime.c
 * @brief Regression tests for function type bindings after temporary scope destruction
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Otestuj spravnou zivotnost funkcnich typu pri zaniku docasnych scope a pri chybe v analyze."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *function_type(DataType argument, DataType result)
{
    AstNode *type = ast_type(TYPE_FUNC, 1);
    ast_list_push(&type->type.params, ast_type(argument, 1));
    type->type.ret = ast_type(result, 1);
    return type;
}

static AstNode *int_lambda(void)
{
    AstNode *lambda = ast_lambda(1);
    ast_list_push(&lambda->lambda.params, ast_param("x", ast_type(TYPE_INT, 1), 1));
    lambda->lambda.body = ast_int_lit(1, 1);
    return lambda;
}

static int run_case(const char *name, int scenario, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFn = ast_fn_def("main", true, 1);
    mainFn->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFn->fnDef.body = ast_block(1);
    ast_list_push(&program->program.fns, mainFn);

    AstNode *mainBody = mainFn->fnDef.body;
    AstNode *inner = NULL;

    AstNode *shortVar = ast_var_def("temp", false, NULL, int_lambda(), 1);
    ast_list_push(&mainBody->block.stmts, ast_if(ast_bool_lit(true, 1), shortVar, NULL, 1));

    if (scenario == 0)
    {
        inner = ast_block(1);
        ast_list_push(&inner->block.stmts, ast_var_def("probe", true, function_type(TYPE_INT, TYPE_INT), NULL, 1));

        AstNode *call = ast_call("probe", 1);
        ast_list_push(&call->call.args, ast_int_lit(1, 1));
        ast_list_push(&inner->block.stmts, call);

        ast_list_push(&mainBody->block.stmts, ast_if(ast_bool_lit(true, 1), inner, NULL, 1));
    }
    else if (scenario == 1)
    {
        inner = ast_block(1);
        ast_list_push(&inner->block.stmts, ast_var_def("probe", false, NULL, int_lambda(), 1));

        AstNode *call = ast_call("probe", 1);
        ast_list_push(&call->call.args, ast_int_lit(1, 1));
        ast_list_push(&inner->block.stmts, call);

        ast_list_push(&mainBody->block.stmts, ast_if(ast_bool_lit(true, 1), inner, NULL, 1));
    }
    else if (scenario == 2)
    {
        AstNode *call = ast_call("temp", 1);
        ast_list_push(&call->call.args, ast_int_lit(1, 1));
        ast_list_push(&mainBody->block.stmts, call);
    }
    else if (scenario == 3)
    {
        inner = ast_block(1);
        ast_list_push(&inner->block.stmts, ast_var_def("fn", false, NULL, int_lambda(), 1));
        ast_list_push(&inner->block.stmts, ast_id("missing", 1));

        ast_list_push(&mainBody->block.stmts, ast_if(ast_bool_lit(true, 1), inner, NULL, 1));
    }
    else
    {
        ast_list_push(&mainBody->block.stmts, ast_var_def("fn", false, NULL, int_lambda(), 1));
        ast_list_push(&mainBody->block.stmts, ast_var_def("fn", false, NULL, int_lambda(), 1));
    }

    ast_list_push(&mainBody->block.stmts, ast_unit_lit(1));

    int actual = semantic_analyze(program);
    int failed = actual != expected;

    printf("%s %s: expected %d, got %d\n",
           failed ? "FAIL" : "PASS", name, expected, actual);

    if (inner != NULL && inner->block.localSymtable != NULL)
    {
        symtable_free(inner->block.localSymtable);
        inner->block.localSymtable = NULL;
    }

    if (mainBody->block.localSymtable != NULL)
    {
        symtable_free(mainBody->block.localSymtable);
        mainBody->block.localSymtable = NULL;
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

    failed += run_case("uninitialized function after freed scope", 0, 3);
    failed += run_case("new function after freed scope", 1, 0);
    failed += run_case("temporary function out of scope", 2, 3);
    failed += run_case("binding cleanup after branch error", 3, 3);
    failed += run_case("binding cleanup after duplicate name", 4, 4);

    return failed != 0;
}