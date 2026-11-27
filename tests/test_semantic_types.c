/**
 * @file test_semantic_types.c
 * @brief Tests for basic semantic type checking
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "vytvor testy pro zakladni typovou kontrolu val a var vcetne odvozeni typu a konverze int na double"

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

static int test_correct_int_type(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_wrong_int_type(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_double_lit(2.5, 1), 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_wrong_string_type(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_STRING, 1), ast_int_lit(10, 1), 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_int_to_double(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_DOUBLE, 1), ast_int_lit(10, 1), 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_inferred_int(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, ast_int_lit(10, 1), 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *x = symtable_get_member(mainFunction->fnDef.body->block.localSymtable, "x");

    int failed = result != 0 || x == NULL || x->dataType != TYPE_INT;

    cleanup_program(program);

    return failed;
}

static int test_inferred_string(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, ast_string_lit("hello", 1), 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *x = symtable_get_member(mainFunction->fnDef.body->block.localSymtable, "x");

    int failed = result != 0 || x == NULL || x->dataType != TYPE_STRING;

    cleanup_program(program);

    return failed;
}

static int test_inferred_from_variable(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, ast_int_lit(10, 1), 1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("y", false, NULL, ast_id("x", 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *y = symtable_get_member(mainFunction->fnDef.body->block.localSymtable, "y");

    int failed = result != 0 || y == NULL || y->dataType != TYPE_INT;

    cleanup_program(program);

    return failed;
}

static int test_inferred_from_builtin(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *call = ast_call("readInt", 1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, call, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *x = symtable_get_member(mainFunction->fnDef.body->block.localSymtable, "x");

    int failed = result != 0 || x == NULL || x->dataType != TYPE_INT;

    cleanup_program(program);

    return failed;
}

// AI-assisted code
// Prompt: "pridej testy pro typovani binarnich a unarnich vyrazu podle specifikace IFJ26"

static int test_int_plus_int(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *expression = ast_binary(PREC_PLUS, ast_int_lit(10, 1), ast_int_lit(20, 1), 1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, expression, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    SymtableMember *x = symtable_get_member(mainFunction->fnDef.body->block.localSymtable, "x");

    int failed = result != 0 || x == NULL || x->dataType != TYPE_INT;

    cleanup_program(program);

    return failed;
}

static int test_int_plus_double(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *expression = ast_binary(PREC_PLUS, ast_int_lit(10, 1), ast_double_lit(2.5, 1), 1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, expression, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    SymtableMember *x = symtable_get_member(mainFunction->fnDef.body->block.localSymtable, "x");

    int failed = result != 0 || x == NULL || x->dataType != TYPE_DOUBLE;

    cleanup_program(program);

    return failed;
}

static int test_string_plus_string(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *expression = ast_binary(PREC_PLUS, ast_string_lit("hello", 1), ast_string_lit("world", 1), 1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, expression, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    SymtableMember *x = symtable_get_member(mainFunction->fnDef.body->block.localSymtable, "x");

    int failed = result != 0 || x == NULL || x->dataType != TYPE_STRING;

    cleanup_program(program);

    return failed;
}

static int test_invalid_string_minus_string(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *expression = ast_binary(PREC_MINUS, ast_string_lit("a", 1), ast_string_lit("b", 1), 1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, expression, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_numeric_comparison(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *expression = ast_binary(PREC_LESS, ast_int_lit(10, 1), ast_double_lit(20.0, 1), 1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, expression, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    SymtableMember *x = symtable_get_member(mainFunction->fnDef.body->block.localSymtable, "x");

    int failed = result != 0 || x == NULL || x->dataType != TYPE_BOOLEAN;

    cleanup_program(program);

    return failed;
}

static int test_invalid_comparison(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *expression = ast_binary(PREC_LESS, ast_string_lit("a", 1), ast_int_lit(10, 1), 1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, expression, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_unary_minus(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *expression = ast_unary(PREC_MINUS, ast_int_lit(10, 1), 1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, expression, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    SymtableMember *x = symtable_get_member(mainFunction->fnDef.body->block.localSymtable, "x");

    int failed = result != 0 || x == NULL || x->dataType != TYPE_INT;

    cleanup_program(program);

    return failed;
}

static int test_invalid_unary_minus(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *expression = ast_unary(PREC_MINUS, ast_string_lit("hello", 1), 1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, expression, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_boolean_not(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *expression = ast_unary(PREC_NOT, ast_bool_lit(true, 1), 1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, expression, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    SymtableMember *x = symtable_get_member(mainFunction->fnDef.body->block.localSymtable, "x");

    int failed = result != 0 || x == NULL || x->dataType != TYPE_BOOLEAN;

    cleanup_program(program);

    return failed;
}

static int test_invalid_boolean_not(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *expression = ast_unary(PREC_NOT, ast_int_lit(10, 1), 1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, expression, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += test_correct_int_type();
    failed += test_wrong_int_type();
    failed += test_wrong_string_type();
    failed += test_int_to_double();
    failed += test_inferred_int();
    failed += test_inferred_string();
    failed += test_inferred_from_variable();
    failed += test_inferred_from_builtin();
    failed += test_int_plus_int();
    failed += test_int_plus_double();
    failed += test_string_plus_string();
    failed += test_invalid_string_minus_string();
    failed += test_numeric_comparison();
    failed += test_invalid_comparison();
    failed += test_unary_minus();
    failed += test_invalid_unary_minus();
    failed += test_boolean_not();
    failed += test_invalid_boolean_not();

    if (failed == 0)
    {
        printf("Semantic basic type tests passed\n");
        return 0;
    }

    printf("%d semantic basic type tests failed\n", failed);
    return 1;
}