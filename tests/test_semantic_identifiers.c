/**
 * @file test_semantic_identifiers.c
 * @brief Tests for semantic identifier lookup
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "vytvor testy pro hledani promennych ve scope a pouziti promenne pred definici nebo neexistujici promenne"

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

        if (function->fnDef.body != NULL &&
            function->fnDef.body->kind == AST_BLOCK &&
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

static int test_defined_variable(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    // define x first
    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_INT, 1),
                              ast_int_lit(10, 1), 1));

    // use x after its definition
    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("y", false, ast_type(TYPE_INT, 2),
                              ast_id("x", 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_variable_before_definition(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    // use x before it is defined
    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("y", false, ast_type(TYPE_INT, 1),
                              ast_id("x", 1), 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_INT, 2),
                              ast_int_lit(10, 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 3;

    cleanup_program(program);

    return failed;
}

static int test_unknown_variable(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    // variable does not exist
    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_id("unknown", 1));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 3;

    cleanup_program(program);

    return failed;
}

static int test_parameter_is_visible(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false);

    // parameter is already available in function scope
    ast_list_push(&foo->fnDef.params,
                  ast_param("x", ast_type(TYPE_INT, 1), 1));

    ast_list_push(&foo->fnDef.body->block.stmts,
                  ast_var_def("y", false, ast_type(TYPE_INT, 2),
                              ast_id("x", 2), 2));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, create_function("main", true));

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

// AI-assisted code
// Prompt: "Pridej testy pro identifikatory uvnitr binarnich a unarnich vyrazu"

static int test_defined_variable_in_binary_expression(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    // define x first
    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_INT, 1),
                              ast_int_lit(10, 1), 1));

    // use x inside binary expression
    AstNode *expression = ast_binary(PREC_PLUS,
                                     ast_id("x", 2),
                                     ast_int_lit(5, 2),
                                     2);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("y", false, ast_type(TYPE_INT, 2),
                              expression, 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_unknown_variable_in_binary_expression(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    // unknown variable is used inside expression
    AstNode *expression = ast_binary(PREC_PLUS,
                                     ast_id("unknown", 1),
                                     ast_int_lit(5, 1),
                                     1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("y", false, ast_type(TYPE_INT, 1),
                              expression, 1));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 3;

    cleanup_program(program);

    return failed;
}

static int test_unknown_variable_in_unary_expression(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    // unknown variable is used inside unary expression
    AstNode *expression = ast_unary(PREC_MINUS,
                                    ast_id("unknown", 1),
                                    1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("y", false, ast_type(TYPE_INT, 1),
                              expression, 1));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 3;

    cleanup_program(program);

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += test_defined_variable();
    failed += test_variable_before_definition();
    failed += test_unknown_variable();
    failed += test_parameter_is_visible();
    failed += test_defined_variable_in_binary_expression();
    failed += test_unknown_variable_in_binary_expression();
    failed += test_unknown_variable_in_unary_expression();

    if (failed == 0)
    {
        printf("Semantic identifier tests passed\n");
        return 0;
    }

    printf("%d semantic identifier tests failed\n", failed);
    return 1;
}