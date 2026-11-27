/**
 * @file test_semantic_calls.c
 * @brief Tests for semantic function calls
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "vytvor testy pro volani existujici a neexistujici funkce a kontrolu poctu argumentu"

#include "ast.h"
#include "semantic.h"

#include <stdio.h>

static AstNode *create_function(char *name, bool isMain)
{
    AstNode *function = ast_fn_def(name, isMain, 1);
    function->fnDef.retType = ast_type(TYPE_UNIT, 1);
    function->fnDef.body = ast_block(1);

    return function;
}

static void cleanup_program(AstNode *program)
{
    for (size_t i = 0; i < program->program.fns.count; i++)
    {
        AstNode *function = program->program.fns.items[i];

        if (function->fnDef.body != NULL && function->fnDef.body->kind == AST_BLOCK &&
            function->fnDef.body->block.localSymtable != NULL)
        {
            symtable_free(function->fnDef.body->block.localSymtable);
            function->fnDef.body->block.localSymtable = NULL;
        }
    }

    if (program->program.globalSymtable != NULL)
    {
        symtable_free(program->program.globalSymtable);
        program->program.globalSymtable = NULL;
    }

    ast_free_all();
}

static int test_valid_builtin_call(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("print", 1);
    ast_list_push(&call->call.args, ast_string_lit("hello", 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_unknown_function(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_call("unknown", 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 3;

    cleanup_program(program);

    return failed;
}

static int test_wrong_builtin_argument_count(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("chr", 1);
    ast_list_push(&call->call.args, ast_int_lit(65, 1));
    ast_list_push(&call->call.args, ast_int_lit(66, 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 5;

    cleanup_program(program);

    return failed;
}

static int test_valid_user_function_call(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = create_function("foo", false);
    ast_list_push(&foo->fnDef.params, ast_param("x", ast_type(TYPE_INT, 1), 1));

    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("foo", 2);
    ast_list_push(&call->call.args, ast_int_lit(10, 2));

    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_wrong_user_function_argument_count(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = create_function("foo", false);
    ast_list_push(&foo->fnDef.params, ast_param("x", ast_type(TYPE_INT, 1), 1));

    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("foo", 2);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 5;

    cleanup_program(program);

    return failed;
}

static int test_forward_function_call(void)
{
    AstNode *program = ast_program(1);

    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("foo", 1);
    ast_list_push(&call->call.args, ast_int_lit(10, 1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);

    AstNode *foo = create_function("foo", false);
    ast_list_push(&foo->fnDef.params, ast_param("x", ast_type(TYPE_INT, 2), 2));

    ast_list_push(&program->program.fns, mainFunction);
    ast_list_push(&program->program.fns, foo);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_unknown_variable_in_argument(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("print", 1);
    ast_list_push(&call->call.args, ast_id("unknown", 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 3;

    cleanup_program(program);

    return failed;
}

// AI-assisted code
// Prompt: "Pridej testy pro kontrolu typu argumentu vestavenych a uzivatelskych funkci"

static int test_wrong_builtin_argument_type(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("chr", 1);
    ast_list_push(&call->call.args, ast_string_lit("hello", 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 5;

    cleanup_program(program);

    return failed;
}

static int test_correct_builtin_argument_type(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("chr", 1);
    ast_list_push(&call->call.args, ast_int_lit(65, 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_user_function_int_to_double(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = create_function("foo", false);
    ast_list_push(&foo->fnDef.params, ast_param("x", ast_type(TYPE_DOUBLE, 1), 1));

    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("foo", 2);
    ast_list_push(&call->call.args, ast_int_lit(10, 2));

    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_user_function_double_to_int(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = create_function("foo", false);
    ast_list_push(&foo->fnDef.params, ast_param("x", ast_type(TYPE_INT, 1), 1));

    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("foo", 2);
    ast_list_push(&call->call.args, ast_double_lit(2.5, 2));

    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 5;

    cleanup_program(program);

    return failed;
}

static int test_user_function_wrong_string_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = create_function("foo", false);
    ast_list_push(&foo->fnDef.params, ast_param("x", ast_type(TYPE_STRING, 1), 1));

    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("foo", 2);
    ast_list_push(&call->call.args, ast_int_lit(10, 2));

    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 5;

    cleanup_program(program);

    return failed;
}

static int test_any_argument(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("print", 1);
    ast_list_push(&call->call.args, ast_int_lit(10, 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts, call);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += test_valid_builtin_call();
    failed += test_unknown_function();
    failed += test_wrong_builtin_argument_count();
    failed += test_valid_user_function_call();
    failed += test_wrong_user_function_argument_count();
    failed += test_forward_function_call();
    failed += test_unknown_variable_in_argument();
    failed += test_wrong_builtin_argument_type();
    failed += test_correct_builtin_argument_type();
    failed += test_user_function_int_to_double();
    failed += test_user_function_double_to_int();
    failed += test_user_function_wrong_string_type();
    failed += test_any_argument();

    if (failed == 0)
    {
        printf("Semantic function call tests passed\n");
        return 0;
    }

    printf("%d semantic function call tests failed\n", failed);
    return 1;
}