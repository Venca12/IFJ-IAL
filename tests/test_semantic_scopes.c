/**
 * @file test_semantic_scopes.c
 * @brief Tests for semantic function scopes
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro lokalni scope funkce a parametry v semanticke analyze"

#include "ast.h"
#include "semantic.h"

#include <stdio.h>

static AstNode *create_function(char *name, bool isMain)
{
    AstNode *function = ast_fn_def(name, isMain, 1);
    function->fnDef.retType = ast_type(TYPE_UNIT, 1);
    function->fnDef.body = ast_block(1);

    ast_list_push(&function->fnDef.body->block.stmts, ast_unit_lit(1));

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

static int test_parameter_scope(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = create_function("foo", false);
    AstNode *parameter = ast_param("x", ast_type(TYPE_INT, 1), 1);

    ast_list_push(&foo->fnDef.params, parameter);
    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, create_function("main", true));

    int result = semantic_analyze(program);

    Symtable *table = foo->fnDef.body->block.localSymtable;
    SymtableMember *member = NULL;

    if (table != NULL)
    {
        member = symtable_get_member(table, "x");
    }

    int failed = result != 0 ||
                 member == NULL ||
                 member->dataType != TYPE_INT ||
                 member->var.isModifiable;

    cleanup_program(program);

    return failed;
}

static int test_duplicate_parameters(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = create_function("foo", false);

    ast_list_push(&foo->fnDef.params, ast_param("x", ast_type(TYPE_INT, 1), 1));
    ast_list_push(&foo->fnDef.params, ast_param("x", ast_type(TYPE_INT, 1), 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, create_function("main", true));

    int result = semantic_analyze(program);
    int failed = result != 4;

    cleanup_program(program);

    return failed;
}

static int test_separate_function_scopes(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = create_function("foo", false);
    AstNode *bar = create_function("bar", false);

    ast_list_push(&foo->fnDef.params, ast_param("x", ast_type(TYPE_INT, 1), 1));
    ast_list_push(&bar->fnDef.params, ast_param("x", ast_type(TYPE_STRING, 1), 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, bar);
    ast_list_push(&program->program.fns, create_function("main", true));

    int result = semantic_analyze(program);

    SymtableMember *fooX = symtable_get_member(foo->fnDef.body->block.localSymtable, "x");
    SymtableMember *barX = symtable_get_member(bar->fnDef.body->block.localSymtable, "x");

    int failed = result != 0 ||
                 fooX == NULL ||
                 barX == NULL ||
                 fooX->dataType != TYPE_INT ||
                 barX->dataType != TYPE_STRING;

    cleanup_program(program);

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += test_parameter_scope();
    failed += test_duplicate_parameters();
    failed += test_separate_function_scopes();

    if (failed == 0)
    {
        printf("Semantic scope tests passed\n");
        return 0;
    }

    printf("%d semantic scope tests failed\n", failed);
    return 1;
}