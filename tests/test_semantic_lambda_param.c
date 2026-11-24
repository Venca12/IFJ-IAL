/**
 * @file test_semantic_lambda_param.c
 * @brief Tests for calling function-typed parameters
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro volani funkcnich parametru a kontrolu jejich argumentu v IFJ26 LAMBDAS."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *function_type(int parameterCount, DataType parameterType, DataType resultType)
{
    AstNode *type = ast_type(TYPE_FUNC, 1);

    for (int i = 0; i < parameterCount; i++)
    {
        ast_list_push(&type->type.params, ast_type(parameterType, 1));
    }

    type->type.ret = ast_type(resultType, 1);
    return type;
}

static int run_case(const char *name, int kind, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *caller = ast_fn_def("apply", false, 1);

    AstNode *functionType = function_type(kind == 4 ? 0 : 1, TYPE_INT, kind == 5 ? TYPE_BOOLEAN : TYPE_INT);

    ast_list_push(&caller->fnDef.params, ast_param("f", functionType, 1));

    AstNode *call = ast_call("f", 1);

    if (kind != 4 && kind != 3)
    {
        if (kind == 1)
        {
            ast_list_push(&call->call.args, ast_string_lit("bad", 1));
        }
        else
        {
            ast_list_push(&call->call.args, ast_int_lit(2, 1));
        }
    }

    if (kind == 2)
    {
        ast_list_push(&call->call.args, ast_int_lit(3, 1));
    }

    caller->fnDef.body = call;
    caller->fnDef.retType = ast_type(kind == 5 ? TYPE_BOOLEAN : TYPE_INT, 1);

    ast_list_push(&program->program.fns, caller);

    AstNode *mainFunction = ast_fn_def("main", true, 1);
    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_unit_lit(1);

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != expected;

    if (failed)
    {
        printf("FAIL %s: expected %d, got %d\n", name, expected, result);
    }
    else
    {
        printf("PASS %s\n", name);
    }

    if (program->program.globalSymtable != NULL)
    {
        symtable_free(program->program.globalSymtable);
    }

    ast_free_all();
    return failed;
}

static int run_lambda_case(const char *name, int invalid, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);

    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_block(1);

    AstNode *lambda = ast_lambda(1);

    ast_list_push(&lambda->lambda.params, ast_param("f", function_type(1, TYPE_INT, TYPE_INT), 1));

    lambda->lambda.body = ast_call("f", 1);

    if (invalid)
    {
        ast_list_push(&lambda->lambda.body->call.args, ast_string_lit("bad", 1));
    }
    else
    {
        ast_list_push(&lambda->lambda.body->call.args, ast_int_lit(9, 1));
    }

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("fn", false, NULL, lambda, 1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_unit_lit(1));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != expected;

    if (failed)
    {
        printf("FAIL %s: expected %d, got %d\n", name, expected, result);
    }
    else
    {
        printf("PASS %s\n", name);
    }

    if (mainFunction->fnDef.body->block.localSymtable != NULL)
    {
        symtable_free(mainFunction->fnDef.body->block.localSymtable);
    }

    if (program->program.globalSymtable != NULL)
    {
        symtable_free(program->program.globalSymtable);
    }

    ast_free_all();
    return failed;
}

int main(void)
{
    int failed = 0;

    failed += run_case("function parameter call", 0, 0);
    failed += run_case("wrong function parameter argument type", 1, 5);
    failed += run_case("too many arguments", 2, 5);
    failed += run_case("missing function parameter argument", 3, 5);
    failed += run_case("zero argument function parameter", 4, 0);
    failed += run_case("function parameter Boolean result", 5, 0);

    failed += run_lambda_case("lambda parameter function call", 0, 0);
    failed += run_lambda_case("lambda parameter wrong argument", 1, 5);

    if (failed == 0)
    {
        printf("Semantic lambda parameter tests passed\n");
        return 0;
    }

    printf("%d semantic lambda parameter tests failed\n", failed);
    return 1;
}