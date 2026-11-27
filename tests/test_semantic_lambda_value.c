/**
 * @file test_semantic_lambda_value.c
 * @brief Tests for passing function values as arguments
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro predavani pojmenovanych funkci a lambd jako hodnot, kontrolu funkcnich typu a aliasu."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *function_type(DataType paramType, DataType returnType)
{
    AstNode *type = ast_type(TYPE_FUNC, 1);
    ast_list_push(&type->type.params, ast_type(paramType, 1));
    type->type.ret = ast_type(returnType, 1);
    return type;
}

static AstNode *make_lambda(DataType paramType, DataType resultType)
{
    AstNode *lambda = ast_lambda(1);
    ast_list_push(&lambda->lambda.params, ast_param("x", ast_type(paramType, 1), 1));

    if (resultType == TYPE_STRING)
    {
        lambda->lambda.body = ast_string_lit("hello", 1);
    }
    else if (resultType == TYPE_INT)
    {
        lambda->lambda.body = ast_int_lit(10, 1);
    }
    else
    {
        lambda->lambda.body = ast_double_lit(2.0, 1);
    }

    return lambda;
}

static void add_function(AstNode *program, const char *name, DataType paramType, DataType resultType, bool hasParam,
                         bool inferred)
{
    AstNode *function = ast_fn_def(name, false, 1);

    if (hasParam)
    {
        ast_list_push(&function->fnDef.params, ast_param("x", ast_type(paramType, 1), 1));
    }

    if (!inferred)
    {
        function->fnDef.retType = ast_type(resultType, 1);
    }

    if (resultType == TYPE_STRING)
    {
        function->fnDef.body = ast_string_lit("hello", 1);
    }
    else if (hasParam && paramType == resultType)
    {
        function->fnDef.body = ast_id("x", 1);
    }
    else
    {
        function->fnDef.body = ast_int_lit(3, 1);
    }

    ast_list_push(&program->program.fns, function);
}

static int run_case(const char *name, int kind, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);
    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_block(1);
    AstNode *body = mainFunction->fnDef.body;

    AstNode *argument = NULL;
    const char *callee = "apply";

    if (kind == 0 || kind == 11 || kind == 12)
    {
        argument = ast_id("foo", 1);
    }
    else if (kind == 1)
    {
        argument = ast_id("fooDouble", 1);
    }
    else if (kind == 2)
    {
        argument = ast_id("fooString", 1);
    }
    else if (kind == 3)
    {
        argument = ast_id("fooZero", 1);
    }
    else if (kind == 4)
    {
        argument = ast_id("fooInferred", 1);
    }
    else if (kind == 5)
    {
        argument = ast_id("unknown", 1);
    }
    else if (kind == 6)
    {
        ast_list_push(&body->block.stmts, ast_var_def("ordinary", false, NULL, ast_int_lit(1, 1), 1));
        argument = ast_id("ordinary", 1);
    }
    else if (kind == 7 || kind == 8)
    {
        DataType param = TYPE_INT;

        if (kind == 8)
        {
            param = TYPE_DOUBLE;
        }

        ast_list_push(&body->block.stmts,
                      ast_var_def("local", false, function_type(param, TYPE_INT), make_lambda(param, TYPE_INT), 1));
        argument = ast_id("local", 1);
    }
    else if (kind == 9)
    {
        argument = make_lambda(TYPE_INT, TYPE_INT);
    }
    else if (kind == 10)
    {
        argument = make_lambda(TYPE_INT, TYPE_STRING);
    }
    else if (kind == 13)
    {
        argument = ast_id("chr", 1);
        callee = "applyString";
    }
    else if (kind == 14)
    {
        argument = ast_int_lit(1, 1);
    }

    if (kind == 11 || kind == 12)
    {
        DataType resultType = TYPE_INT;

        if (kind == 12)
        {
            resultType = TYPE_DOUBLE;
        }

        ast_list_push(&body->block.stmts,
                      ast_var_def("alias", false, function_type(TYPE_INT, resultType), argument, 1));
        argument = ast_id("alias", 1);
    }

    AstNode *call = ast_call(callee, 1);
    ast_list_push(&call->call.args, argument);
    ast_list_push(&body->block.stmts, call);
    ast_list_push(&body->block.stmts, ast_unit_lit(1));
    ast_list_push(&program->program.fns, mainFunction);

    AstNode *apply = ast_fn_def("apply", false, 1);
    ast_list_push(&apply->fnDef.params, ast_param("f", function_type(TYPE_INT, TYPE_INT), 1));
    apply->fnDef.retType = ast_type(TYPE_INT, 1);
    apply->fnDef.body = ast_call("f", 1);
    ast_list_push(&apply->fnDef.body->call.args, ast_int_lit(10, 1));
    ast_list_push(&program->program.fns, apply);

    AstNode *applyString = ast_fn_def("applyString", false, 1);
    ast_list_push(&applyString->fnDef.params, ast_param("f", function_type(TYPE_INT, TYPE_STRING), 1));
    applyString->fnDef.retType = ast_type(TYPE_STRING, 1);
    applyString->fnDef.body = ast_call("f", 1);
    ast_list_push(&applyString->fnDef.body->call.args, ast_int_lit(10, 1));
    ast_list_push(&program->program.fns, applyString);

    add_function(program, "foo", TYPE_INT, TYPE_INT, true, false);
    add_function(program, "fooDouble", TYPE_DOUBLE, TYPE_INT, true, false);
    add_function(program, "fooString", TYPE_INT, TYPE_STRING, true, false);
    add_function(program, "fooZero", TYPE_INT, TYPE_INT, false, false);
    add_function(program, "fooInferred", TYPE_INT, TYPE_INT, true, true);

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

    if (body->block.localSymtable != NULL)
    {
        symtable_free(body->block.localSymtable);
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

    failed += run_case("named function as argument", 0, 0);
    failed += run_case("wrong function parameter type", 1, 5);
    failed += run_case("wrong function result type", 2, 5);
    failed += run_case("wrong function parameter count", 3, 5);
    failed += run_case("inferred function as argument", 4, 0);
    failed += run_case("unknown function value", 5, 3);
    failed += run_case("ordinary variable is not a function", 6, 5);
    failed += run_case("local lambda as argument", 7, 0);
    failed += run_case("wrong local lambda type", 8, 5);
    failed += run_case("direct lambda as argument", 9, 0);
    failed += run_case("direct lambda wrong result", 10, 5);
    failed += run_case("named function in typed alias", 11, 0);
    failed += run_case("named function alias wrong type", 12, 6);
    failed += run_case("builtin function as argument", 13, 0);
    failed += run_case("integer as function argument", 14, 5);

    if (failed == 0)
    {
        printf("Semantic lambda value tests passed\n");
        return 0;
    }

    printf("%d semantic lambda value tests failed\n", failed);
    return 1;
}