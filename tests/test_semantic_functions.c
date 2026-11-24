/**
 * @file test_semantic_functions.c
 * @brief Tests for semantic function collection
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro prvni pruchod semantiky pres funkce, duplicity a pravidla pro main"

#include "ast.h"
#include "semantic.h"

#include <stdio.h>

static AstNode *create_function(char *name, bool isMain, DataType returnType)
{
    AstNode *function = ast_fn_def(name, isMain, 1);
    function->fnDef.retType = ast_type(returnType, 1);

    if (returnType == TYPE_INT)
    {
        function->fnDef.body = ast_int_lit(0, 1);
    }
    else if (returnType == TYPE_DOUBLE)
    {
        function->fnDef.body = ast_double_lit(0.0, 1);
    }
    else if (returnType == TYPE_STRING)
    {
        function->fnDef.body = ast_string_lit("", 1);
    }
    else if (returnType == TYPE_BOOLEAN)
    {
        function->fnDef.body = ast_bool_lit(false, 1);
    }
    else
    {
        function->fnDef.body = ast_unit_lit(1);
    }

    return function;
}

static void cleanup_program(AstNode *program)
{
    if (program->program.globalSymtable != NULL)
    {
        symtable_free(program->program.globalSymtable);
        program->program.globalSymtable = NULL;
    }

    ast_free_all();
}

static int test_valid_functions(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *fooMember = symtable_get_member(program->program.globalSymtable, "foo");
    SymtableMember *mainMember = symtable_get_member(program->program.globalSymtable, "main");

    int failed = result != 0 || fooMember == NULL || mainMember == NULL;

    cleanup_program(program);

    return failed;
}

static int test_missing_main(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = create_function("foo", false, TYPE_UNIT);
    ast_list_push(&program->program.fns, foo);

    int result = semantic_analyze(program);
    int failed = result != 3;

    cleanup_program(program);

    return failed;
}

static int test_duplicate_function(void)
{
    AstNode *program = ast_program(1);

    ast_list_push(&program->program.fns, create_function("foo", false, TYPE_UNIT));
    ast_list_push(&program->program.fns, create_function("foo", false, TYPE_UNIT));
    ast_list_push(&program->program.fns, create_function("main", true, TYPE_UNIT));

    int result = semantic_analyze(program);
    int failed = result != 4;

    cleanup_program(program);

    return failed;
}

static int test_builtin_redefinition(void)
{
    AstNode *program = ast_program(1);

    ast_list_push(&program->program.fns, create_function("print", false, TYPE_UNIT));
    ast_list_push(&program->program.fns, create_function("main", true, TYPE_UNIT));

    int result = semantic_analyze(program);
    int failed = result != 4;

    cleanup_program(program);

    return failed;
}

static int test_multiple_main(void)
{
    AstNode *program = ast_program(1);

    ast_list_push(&program->program.fns, create_function("first", true, TYPE_UNIT));
    ast_list_push(&program->program.fns, create_function("second", true, TYPE_UNIT));

    int result = semantic_analyze(program);
    int failed = result != 4;

    cleanup_program(program);

    return failed;
}

static int test_main_with_parameter(void)
{
    AstNode *program = ast_program(1);

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    AstNode *parameter = ast_param("x", ast_type(TYPE_INT, 1), 1);
    ast_list_push(&mainFunction->fnDef.params, parameter);

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 5;

    cleanup_program(program);

    return failed;
}

static int test_main_wrong_return_type(void)
{
    AstNode *program = ast_program(1);

    ast_list_push(&program->program.fns, create_function("main", true, TYPE_INT));

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += test_valid_functions();
    failed += test_missing_main();
    failed += test_duplicate_function();
    failed += test_builtin_redefinition();
    failed += test_multiple_main();
    failed += test_main_with_parameter();
    failed += test_main_wrong_return_type();

    if (failed == 0)
    {
        printf("Semantic function tests passed\n");
        return 0;
    }

    printf("%d semantic function tests failed\n", failed);
    return 1;
}