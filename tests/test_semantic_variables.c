/**
 * @file test_semantic_variables.c
 * @brief Tests for semantic local variables
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro zapis val a var do lokalni tabulky a kontrolu duplicit ve stejnem scope"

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

static int test_val_and_var(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("name", true, ast_type(TYPE_STRING, 2), ast_string_lit("test", 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    Symtable *table = mainFunction->fnDef.body->block.localSymtable;

    SymtableMember *x = table != NULL ? symtable_get_member(table, "x") : NULL;
    SymtableMember *name = table != NULL ? symtable_get_member(table, "name") : NULL;

    int failed = result != 0 ||
                 x == NULL ||
                 name == NULL ||
                 x->dataType != TYPE_INT ||
                 x->var.isModifiable ||
                 name->dataType != TYPE_STRING ||
                 !name->var.isModifiable;

    cleanup_program(program);

    return failed;
}

static int test_variable_without_type(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, NULL, ast_int_lit(10, 1), 1));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    Symtable *table = mainFunction->fnDef.body->block.localSymtable;
    SymtableMember *x = table != NULL ? symtable_get_member(table, "x") : NULL;

    int failed = result != 0 ||
                 x == NULL ||
                 x->dataType != TYPE_INT;

    cleanup_program(program);

    return failed;
}

static int test_duplicate_variable(void)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = create_function("main", true);

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_int_lit(1, 1), 1));

    ast_list_push(&mainFunction->fnDef.body->block.stmts,
                  ast_var_def("x", true, ast_type(TYPE_INT, 2), ast_int_lit(2, 2), 2));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 4;

    cleanup_program(program);

    return failed;
}

static int test_parameter_redefinition(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false);

    ast_list_push(&foo->fnDef.params,
                  ast_param("x", ast_type(TYPE_INT, 1), 1));

    ast_list_push(&foo->fnDef.body->block.stmts,
                  ast_var_def("x", false, ast_type(TYPE_INT, 2), ast_int_lit(1, 2), 2));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, create_function("main", true));

    int result = semantic_analyze(program);
    int failed = result != 4;

    cleanup_program(program);

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += test_val_and_var();
    failed += test_variable_without_type();
    failed += test_duplicate_variable();
    failed += test_parameter_redefinition();

    if (failed == 0)
    {
        printf("Semantic variable tests passed\n");
        return 0;
    }

    printf("%d semantic variable tests failed\n", failed);
    return 1;
}