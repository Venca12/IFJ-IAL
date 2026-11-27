/**
 * @file test_semantic_regressions.c
 * @brief Tests for semantic regression cases
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vygeneruj testy pro kontrolu navratoveho typu main a samostatnych vyrazu v semanticke analyze IFJ26, vcetne
// platnych a neplatnych pripadu."

#include "ast.h"
#include "semantic.h"

#include <stdio.h>

static AstNode *create_block(AstNode *statement)
{
    AstNode *block = ast_block(1);
    ast_list_push(&block->block.stmts, statement);
    return block;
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

static int run_main_test(const char *name, AstNode *body, bool explicitUnit, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);

    if (explicitUnit)
    {
        mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    }

    mainFunction->fnDef.body = body;
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = 0;

    if (result != expected)
    {
        printf("%s: expected %d, got %d\n", name, expected, result);
        failed = 1;
    }

    cleanup_program(program);
    return failed;
}

static int run_forward_test(const char *name, bool returnsUnit, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);

    mainFunction->fnDef.body = create_block(ast_call("later", 1));
    ast_list_push(&program->program.fns, mainFunction);

    AstNode *later = ast_fn_def("later", false, 1);

    if (returnsUnit)
    {
        later->fnDef.body = ast_unit_lit(1);
    }
    else
    {
        later->fnDef.body = ast_int_lit(1, 1);
    }

    ast_list_push(&program->program.fns, later);

    int result = semantic_analyze(program);
    int failed = 0;

    if (result != expected)
    {
        printf("%s: expected %d, got %d\n", name, expected, result);
        failed = 1;
    }

    cleanup_program(program);
    return failed;
}

int main(void)
{
    int failed = 0;
    AstNode *expression;

    failed += run_main_test("main int block", create_block(ast_int_lit(10, 1)), false, 6);
    failed += run_main_test("main double block", create_block(ast_double_lit(2.5, 1)), false, 6);
    failed += run_main_test("main string block", create_block(ast_string_lit("abc", 1)), false, 6);
    failed += run_main_test("main unit block", create_block(ast_unit_lit(1)), false, 0);
    failed += run_main_test("main int one line", ast_int_lit(10, 1), false, 6);
    failed += run_main_test("main unit one line", ast_unit_lit(1), false, 0);
    failed += run_main_test("main explicit unit ignores int", ast_int_lit(10, 1), true, 0);
    failed += run_forward_test("main forward int", false, 6);
    failed += run_forward_test("main forward unit", true, 0);

    expression = ast_binary(PREC_PLUS, ast_int_lit(1, 1), ast_string_lit("x", 1), 1);
    failed += run_main_test("invalid plus", create_block(expression), true, 6);

    expression = ast_binary(PREC_MINUS, ast_string_lit("a", 1), ast_string_lit("b", 1), 1);
    failed += run_main_test("invalid minus", create_block(expression), true, 6);

    expression = ast_binary(PREC_DIVIDE, ast_int_lit(1, 1), ast_string_lit("b", 1), 1);
    failed += run_main_test("invalid division", create_block(expression), true, 6);

    expression = ast_binary(PREC_LESS, ast_int_lit(1, 1), ast_string_lit("b", 1), 1);
    failed += run_main_test("invalid comparison", create_block(expression), true, 6);

    expression = ast_binary(PREC_AND, ast_int_lit(1, 1), ast_int_lit(2, 1), 1);
    failed += run_main_test("invalid and", create_block(expression), true, 6);

    expression = ast_unary(PREC_NOT, ast_int_lit(1, 1), 1);
    failed += run_main_test("invalid not", create_block(expression), true, 6);

    expression = ast_binary(PREC_PLUS, ast_string_lit("a", 1), ast_string_lit("b", 1), 1);
    failed += run_main_test("valid string plus", create_block(expression), true, 0);

    expression = ast_binary(PREC_PLUS, ast_int_lit(1, 1), ast_double_lit(2.5, 1), 1);
    failed += run_main_test("valid numeric plus", create_block(expression), true, 0);

    expression = ast_binary(PREC_EQUAL, ast_int_lit(1, 1), ast_double_lit(1.0, 1), 1);
    failed += run_main_test("valid numeric comparison", create_block(expression), true, 0);

    expression = ast_unary(PREC_MINUS, ast_int_lit(1, 1), 1);
    failed += run_main_test("valid unary minus", create_block(expression), true, 0);

    expression = ast_unary(PREC_NOT, ast_bool_lit(true, 1), 1);
    failed += run_main_test("valid not", create_block(expression), true, 0);

    expression = ast_binary(PREC_OR, ast_bool_lit(true, 1), ast_bool_lit(false, 1), 1);
    failed += run_main_test("valid or", create_block(expression), true, 0);

    if (failed == 0)
    {
        printf("Semantic regression tests passed\n");
        return 0;
    }

    printf("%d semantic regression tests failed\n", failed);
    return 1;
}