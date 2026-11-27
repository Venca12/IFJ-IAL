/**
 * @file test_semantic_nested_scopes.c
 * @brief Tests for semantic nested scopes
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro vnorene scope v if a while vcetne viditelnosti promennych a shadowingu."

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

// frees symbol tables stored in nested blocks
static void cleanup_local_tables(AstNode *node)
{
    if (node == NULL)
    {
        return;
    }

    if (node->kind == AST_BLOCK)
    {
        for (size_t i = 0; i < node->block.stmts.count; i++)
        {
            cleanup_local_tables(node->block.stmts.items[i]);
        }

        if (node->block.localSymtable != NULL)
        {
            symtable_free(node->block.localSymtable);
            node->block.localSymtable = NULL;
        }
    }
    else if (node->kind == AST_IF)
    {
        cleanup_local_tables(node->ifStmt.thenBranch);
        cleanup_local_tables(node->ifStmt.elseBranch);
    }
    else if (node->kind == AST_WHILE)
    {
        cleanup_local_tables(node->whileStmt.body);
    }
}

static void cleanup_program(AstNode *program)
{
    for (size_t i = 0; i < program->program.fns.count; i++)
    {
        cleanup_local_tables(program->program.fns.items[i]->fnDef.body);
    }

    if (program->program.globalSymtable != NULL)
    {
        symtable_free(program->program.globalSymtable);
        program->program.globalSymtable = NULL;
    }

    ast_free_all();
}

static int test_outer_variable_visible_inside_if(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));

    AstNode *thenBlock = ast_block(2);
    ast_list_push(&thenBlock->block.stmts, ast_var_def("y", false, ast_type(TYPE_INT, 2), ast_id("x", 2), 2));

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_if(ast_binary(PREC_LESS, ast_int_lit(1, 2), ast_int_lit(2, 2), 2), thenBlock, NULL, 2));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_inner_variable_not_visible_outside(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *thenBlock = ast_block(1);
    ast_list_push(&thenBlock->block.stmts, ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_if(ast_binary(PREC_LESS, ast_int_lit(1, 1), ast_int_lit(2, 1), 1), thenBlock, NULL, 1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("y", false, ast_type(TYPE_INT, 2), ast_id("x", 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 3;

    cleanup_program(program);

    return failed;
}

static int test_shadowing_in_nested_scope(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));

    AstNode *thenBlock = ast_block(2);
    ast_list_push(&thenBlock->block.stmts, ast_var_def("x", false, ast_type(TYPE_INT, 2), ast_int_lit(20, 2), 2));

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_if(ast_binary(PREC_LESS, ast_int_lit(1, 2), ast_int_lit(2, 2), 2), thenBlock, NULL, 2));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_duplicate_in_nested_scope(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *thenBlock = ast_block(1);

    ast_list_push(&thenBlock->block.stmts, ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));
    ast_list_push(&thenBlock->block.stmts, ast_var_def("x", false, ast_type(TYPE_INT, 2), ast_int_lit(20, 2), 2));

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_if(ast_binary(PREC_LESS, ast_int_lit(1, 1), ast_int_lit(2, 1), 1), thenBlock, NULL, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 4;

    cleanup_program(program);

    return failed;
}

static int test_while_scope(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", true, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));

    AstNode *whileBlock = ast_block(2);
    ast_list_push(&whileBlock->block.stmts, ast_var_def("y", false, ast_type(TYPE_INT, 2), ast_id("x", 2), 2));

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_while(ast_binary(PREC_GREATER, ast_id("x", 2), ast_int_lit(0, 2), 2), whileBlock, 2));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += test_outer_variable_visible_inside_if();
    failed += test_inner_variable_not_visible_outside();
    failed += test_shadowing_in_nested_scope();
    failed += test_duplicate_in_nested_scope();
    failed += test_while_scope();

    if (failed == 0)
    {
        printf("Semantic nested scope tests passed\n");
        return 0;
    }

    printf("%d semantic nested scope tests failed\n", failed);
    return 1;
}