/**
 * @file test_semantic_conditions.c
 * @brief Tests for semantic condition type checking
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "vytvor testy pro kontrolu typu podminek if a while"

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

static int test_valid_if_condition(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *condition = ast_binary(PREC_LESS, ast_int_lit(1, 1), ast_int_lit(2, 1), 1);
    AstNode *thenBlock = ast_block(1);

    ast_list_push(&thenBlock->block.stmts, ast_unit_lit(1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_if(condition, thenBlock, NULL, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_invalid_if_condition(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *thenBlock = ast_block(1);

    ast_list_push(&thenBlock->block.stmts, ast_unit_lit(1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_if(ast_int_lit(10, 1), thenBlock, NULL, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_valid_while_condition(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *condition = ast_binary(PREC_GREATER, ast_int_lit(10, 1), ast_int_lit(5, 1), 1);
    AstNode *whileBlock = ast_block(1);

    ast_list_push(&whileBlock->block.stmts, ast_unit_lit(1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_while(condition, whileBlock, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_invalid_while_condition(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *whileBlock = ast_block(1);

    ast_list_push(&whileBlock->block.stmts, ast_unit_lit(1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_while(ast_string_lit("hello", 1), whileBlock, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_invalid_types_inside_condition(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    AstNode *condition = ast_binary(PREC_LESS, ast_string_lit("hello", 1), ast_int_lit(10, 1), 1);
    AstNode *thenBlock = ast_block(1);

    ast_list_push(&thenBlock->block.stmts, ast_unit_lit(1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_if(condition, thenBlock, NULL, 1));
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += test_valid_if_condition();
    failed += test_invalid_if_condition();
    failed += test_valid_while_condition();
    failed += test_invalid_while_condition();
    failed += test_invalid_types_inside_condition();

    if (failed == 0)
    {
        printf("Semantic condition tests passed\n");
        return 0;
    }

    printf("%d semantic condition tests failed\n", failed);
    return 1;
}