/**
 * @file test_semantic_lambda_return_assignment.c
 * @brief Tests for returning and assigning function values
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy vraceni a prirazovani funkcnich hodnot a kontroly signatur."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

typedef enum
{
    RETURN_EXPLICIT,
    RETURN_ONELINE,
    RETURN_LAST,
    ASSIGN_VALUE,
    TYPED_INITIALIZER,
    PASS_RESULT
} TestMode;

typedef enum
{
    GOOD_LAMBDA,
    BAD_LAMBDA,
    GOOD_NAMED,
    BAD_NAMED,
    GOOD_LOCAL,
    BAD_LOCAL,
    GOOD_CALL,
    BAD_CALL,
    UNKNOWN_NAME
} ValueKind;

static AstNode *function_type(DataType paramType)
{
    AstNode *type = ast_type(TYPE_FUNC, 1);
    ast_list_push(&type->type.params, ast_type(paramType, 1));
    type->type.ret = ast_type(TYPE_INT, 1);
    return type;
}

static AstNode *lambda_value(DataType paramType)
{
    AstNode *lambda = ast_lambda(1);
    ast_list_push(&lambda->lambda.params, ast_param("x", ast_type(paramType, 1), 1));
    lambda->lambda.body = ast_int_lit(5, 1);
    return lambda;
}

static AstNode *make_value(ValueKind kind)
{
    if (kind == GOOD_LAMBDA)
        return lambda_value(TYPE_INT);
    if (kind == BAD_LAMBDA)
        return lambda_value(TYPE_STRING);
    if (kind == GOOD_NAMED)
        return ast_id("good", 1);
    if (kind == BAD_NAMED)
        return ast_id("bad", 1);
    if (kind == GOOD_LOCAL || kind == BAD_LOCAL)
        return ast_id("local", 1);
    if (kind == GOOD_CALL)
        return ast_call("makeGood", 1);
    if (kind == BAD_CALL)
        return ast_call("makeBad", 1);
    return ast_id("unknown", 1);
}

static void add_function(AstNode *program, const char *name, DataType paramType)
{
    AstNode *function = ast_fn_def(name, false, 1);
    ast_list_push(&function->fnDef.params, ast_param("x", ast_type(paramType, 1), 1));
    function->fnDef.retType = ast_type(TYPE_INT, 1);
    function->fnDef.body = ast_int_lit(5, 1);
    ast_list_push(&program->program.fns, function);
}

static void add_maker(AstNode *program, const char *name, DataType paramType)
{
    AstNode *function = ast_fn_def(name, false, 1);
    function->fnDef.retType = function_type(paramType);
    function->fnDef.body = lambda_value(paramType);
    ast_list_push(&program->program.fns, function);
}

static AstNode *local_definition(ValueKind kind)
{
    DataType paramType = TYPE_INT;

    if (kind == BAD_LOCAL)
    {
        paramType = TYPE_STRING;
    }

    return ast_var_def("local", false, function_type(paramType), lambda_value(paramType), 1);
}

static int run_case(const char *name, TestMode mode, ValueKind kind, int expected)
{
    AstNode *program = ast_program(1);

    AstNode *mainFunction = ast_fn_def("main", true, 1);
    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_block(1);

    AstNode *mainBody = mainFunction->fnDef.body;
    ast_list_push(&program->program.fns, mainFunction);

    add_function(program, "good", TYPE_INT);
    add_function(program, "bad", TYPE_STRING);
    add_maker(program, "makeGood", TYPE_INT);
    add_maker(program, "makeBad", TYPE_STRING);

    AstNode *apply = ast_fn_def("apply", false, 1);
    apply->fnDef.retType = ast_type(TYPE_INT, 1);
    ast_list_push(&apply->fnDef.params, ast_param("f", function_type(TYPE_INT), 1));

    apply->fnDef.body = ast_call("f", 1);
    ast_list_push(&apply->fnDef.body->call.args, ast_int_lit(1, 1));
    ast_list_push(&program->program.fns, apply);

    AstNode *testFunction = NULL;
    AstNode *testBody = NULL;

    if (mode == RETURN_EXPLICIT || mode == RETURN_ONELINE || mode == RETURN_LAST)
    {
        testFunction = ast_fn_def("test", false, 1);
        testFunction->fnDef.retType = function_type(TYPE_INT);
        ast_list_push(&program->program.fns, testFunction);

        if (mode == RETURN_ONELINE)
        {
            testFunction->fnDef.body = make_value(kind);
        }
        else
        {
            testBody = ast_block(1);
            testFunction->fnDef.body = testBody;

            if (kind == GOOD_LOCAL || kind == BAD_LOCAL)
            {
                ast_list_push(&testBody->block.stmts, local_definition(kind));
            }

            AstNode *value = make_value(kind);

            if (mode == RETURN_EXPLICIT)
            {
                value = ast_return(value, 1);
            }

            ast_list_push(&testBody->block.stmts, value);
        }
    }
    else if (mode == ASSIGN_VALUE)
    {
        ast_list_push(&mainBody->block.stmts,
                      ast_var_def("f", true, function_type(TYPE_INT), lambda_value(TYPE_INT), 1));

        if (kind == GOOD_LOCAL || kind == BAD_LOCAL)
        {
            ast_list_push(&mainBody->block.stmts, local_definition(kind));
        }

        ast_list_push(&mainBody->block.stmts, ast_assign("f", make_value(kind), 1));
    }
    else if (mode == TYPED_INITIALIZER)
    {
        ast_list_push(&mainBody->block.stmts, ast_var_def("f", false, function_type(TYPE_INT), make_value(kind), 1));

        AstNode *call = ast_call("f", 1);
        ast_list_push(&call->call.args, ast_int_lit(1, 1));
        ast_list_push(&mainBody->block.stmts, call);
    }
    else
    {
        AstNode *call = ast_call("apply", 1);
        ast_list_push(&call->call.args, make_value(kind));
        ast_list_push(&mainBody->block.stmts, call);
    }

    ast_list_push(&mainBody->block.stmts, ast_unit_lit(1));

    int actual = semantic_analyze(program);
    int failed = actual != expected;

    printf("%s %s: expected %d, got %d\n", failed ? "FAIL" : "PASS", name, expected, actual);

    if (testBody != NULL && testBody->block.localSymtable != NULL)
    {
        symtable_free(testBody->block.localSymtable);
        testBody->block.localSymtable = NULL;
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

    failed += run_case("explicit return lambda", RETURN_EXPLICIT, GOOD_LAMBDA, 0);
    failed += run_case("explicit return mismatched lambda", RETURN_EXPLICIT, BAD_LAMBDA, 6);
    failed += run_case("explicit return named", RETURN_EXPLICIT, GOOD_NAMED, 0);
    failed += run_case("explicit return wrong named", RETURN_EXPLICIT, BAD_NAMED, 6);
    failed += run_case("explicit return local alias", RETURN_EXPLICIT, GOOD_LOCAL, 0);
    failed += run_case("explicit return wrong local alias", RETURN_EXPLICIT, BAD_LOCAL, 6);
    failed += run_case("explicit return call", RETURN_EXPLICIT, GOOD_CALL, 0);
    failed += run_case("explicit return wrong call", RETURN_EXPLICIT, BAD_CALL, 6);

    failed += run_case("one line function returning lambda", RETURN_ONELINE, GOOD_LAMBDA, 0);
    failed += run_case("one line function wrong lambda", RETURN_ONELINE, BAD_LAMBDA, 6);
    failed += run_case("one line function returning named", RETURN_ONELINE, GOOD_NAMED, 0);

    failed += run_case("block last local alias", RETURN_LAST, GOOD_LOCAL, 0);
    failed += run_case("block last wrong local alias", RETURN_LAST, BAD_LOCAL, 6);

    failed += run_case("mutable lambda reassignment", ASSIGN_VALUE, GOOD_LAMBDA, 0);
    failed += run_case("mutable wrong lambda", ASSIGN_VALUE, BAD_LAMBDA, 6);
    failed += run_case("mutable named function", ASSIGN_VALUE, GOOD_NAMED, 0);
    failed += run_case("mutable wrong named function", ASSIGN_VALUE, BAD_NAMED, 6);
    failed += run_case("mutable function alias", ASSIGN_VALUE, GOOD_LOCAL, 0);
    failed += run_case("mutable wrong function alias", ASSIGN_VALUE, BAD_LOCAL, 6);
    failed += run_case("mutable function call", ASSIGN_VALUE, GOOD_CALL, 0);
    failed += run_case("mutable wrong function call", ASSIGN_VALUE, BAD_CALL, 6);

    failed += run_case("typed initialization from function call", TYPED_INITIALIZER, GOOD_CALL, 0);
    failed += run_case("typed initialization from wrong call", TYPED_INITIALIZER, BAD_CALL, 6);

    failed += run_case("passing function call", PASS_RESULT, GOOD_CALL, 0);
    failed += run_case("passing wrong function call", PASS_RESULT, BAD_CALL, 5);

    failed += run_case("return unknown function", RETURN_EXPLICIT, UNKNOWN_NAME, 3);

    if (failed == 0)
    {
        printf("Semantic lambda return and assignment tests passed\n");
        return 0;
    }

    printf("%d semantic lambda return and assignment tests failed\n", failed);
    return 1;
}