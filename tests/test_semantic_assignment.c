/**
 * @file test_semantic_assignment.c
 * @brief Tests for semantic assignments
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro prirazeni do var val parametru a nedefinovane promenne"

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

        if (function->fnDef.body != NULL && function->fnDef.body->kind == AST_BLOCK && function->fnDef.body->block.localSymtable != NULL)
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

static int test_assignment_to_var(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", true, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_assign("x", ast_int_lit(20, 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_assignment_to_val(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_assign("x", ast_int_lit(20, 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 7;

    cleanup_program(program);

    return failed;
}

static int test_assignment_to_parameter(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false);

    ast_list_push(&foo->fnDef.params,
                  ast_param("x", ast_type(TYPE_INT, 1), 1));

    ast_list_push(&foo->fnDef.body->block.stmts,
                  ast_assign("x", ast_int_lit(20, 2), 2));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, create_function("main", true));

    int result = semantic_analyze(program);
    int failed = result != 7;

    cleanup_program(program);

    return failed;
}

static int test_assignment_to_unknown_variable(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_assign("unknown", ast_int_lit(20, 1), 1));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 7;

    cleanup_program(program);

    return failed;
}

static int test_unknown_variable_on_right_side(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", true, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_assign("x", ast_id("unknown", 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 3;

    cleanup_program(program);

    return failed;
}

// AI-assisted code
// Prompt: "Pridej testy pro typovou kontrolu prirazeni vcetne int na double a nekompatibilnich typu."

static int test_assignment_int_to_double(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", true, ast_type(TYPE_DOUBLE, 1), ast_double_lit(1.5, 1), 1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_assign("x", ast_int_lit(10, 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_assignment_double_to_int(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", true, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_assign("x", ast_double_lit(2.5, 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_assignment_wrong_string_type(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", true, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_assign("x", ast_string_lit("hello", 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_assignment_expression_type(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", true, ast_type(TYPE_DOUBLE, 1), ast_double_lit(1.5, 1), 1));

    AstNode *expression = ast_binary(PREC_PLUS, ast_int_lit(10, 2), ast_double_lit(2.5, 2), 2);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_assign("x", expression, 2));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += test_assignment_to_var();
    failed += test_assignment_to_val();
    failed += test_assignment_to_parameter();
    failed += test_assignment_to_unknown_variable();
    failed += test_unknown_variable_on_right_side();
    failed += test_assignment_int_to_double();
    failed += test_assignment_double_to_int();
    failed += test_assignment_wrong_string_type();
    failed += test_assignment_expression_type();

    if (failed == 0)
    {
        printf("Semantic assignment tests passed\n");
        return 0;
    }

    printf("%d semantic assignment tests failed\n", failed);
    return 1;
}