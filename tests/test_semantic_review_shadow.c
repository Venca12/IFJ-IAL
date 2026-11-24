/**
 * @file test_semantic_review_shadow.c
 * @brief Tests for shadowing in function dependency analysis
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy shadowingu lokalnich funkcnich promennych, parametru a skutecne rekurze."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *new_lambda(DataType input, DataType output)
{
    AstNode *lambda = ast_lambda(1);

    ast_list_push(&lambda->lambda.params,
                  ast_param("x", ast_type(input, 1), 1));

    if (output == TYPE_INT)
    {
        lambda->lambda.body = ast_int_lit(1, 1);
    }
    else
    {
        lambda->lambda.body = ast_string_lit("a", 1);
    }

    return lambda;
}

static AstNode *call(const char *name, DataType input)
{
    AstNode *result = ast_call(name, 1);

    if (input == TYPE_INT)
    {
        ast_list_push(&result->call.args, ast_int_lit(1, 1));
    }
    else
    {
        ast_list_push(&result->call.args, ast_string_lit("a", 1));
    }

    return result;
}

static int run_case(const char *name, int kind, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFn = ast_fn_def("main", true, 1);

    mainFn->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFn->fnDef.body = ast_block(1);

    ast_list_push(&program->program.fns, mainFn);

    AstNode *body = mainFn->fnDef.body;
    AstNode *nested = NULL;

    if (kind == 0 || kind == 1)
    {
        ast_list_push(&body->block.stmts,
                      ast_var_def("f", false, NULL, new_lambda(TYPE_INT, TYPE_INT), 1));

        nested = ast_block(1);

        ast_list_push(&nested->block.stmts,
                      ast_var_def("f", false, NULL, new_lambda(TYPE_STRING, TYPE_STRING), 1));

        DataType argumentType = TYPE_STRING;

        if (kind == 1)
        {
            argumentType = TYPE_INT;
        }

        ast_list_push(&nested->block.stmts, call("f", argumentType));

        ast_list_push(&body->block.stmts,
                      ast_if(ast_bool_lit(true, 1), nested, NULL, 1));

        ast_list_push(&body->block.stmts, call("f", TYPE_INT));
    }
    else if (kind == 2 || kind == 3)
    {
        AstNode *foo = ast_fn_def("foo", false, 1);
        foo->fnDef.body = ast_block(1);

        ast_list_push(&foo->fnDef.body->block.stmts,
                      ast_var_def("foo", false, NULL, new_lambda(TYPE_INT, TYPE_INT), 1));

        DataType argumentType = TYPE_INT;

        if (kind == 3)
        {
            argumentType = TYPE_STRING;
        }

        ast_list_push(&foo->fnDef.body->block.stmts, call("foo", argumentType));
        ast_list_push(&program->program.fns, foo);
    }
    else if (kind == 4)
    {
        AstNode *foo = ast_fn_def("foo", false, 1);

        foo->fnDef.retType = ast_type(TYPE_INT, 1);
        ast_list_push(&foo->fnDef.params,
                      ast_param("x", ast_type(TYPE_INT, 1), 1));

        foo->fnDef.body = ast_int_lit(9, 1);
        ast_list_push(&program->program.fns, foo);

        ast_list_push(&body->block.stmts,
                      ast_var_def("foo", false, NULL, new_lambda(TYPE_STRING, TYPE_STRING), 1));

        ast_list_push(&body->block.stmts, call("foo", TYPE_STRING));
    }
    else
    {
        AstNode *foo = ast_fn_def("foo", false, 1);

        if (kind == 5)
        {
            foo->fnDef.body = ast_call("foo", 1);
        }
        else
        {
            foo->fnDef.body = ast_block(1);

            if (kind == 6)
            {
                AstNode *lambda = ast_lambda(1);
                AstNode *functionType = ast_type(TYPE_FUNC, 1);

                ast_list_push(&functionType->type.params, ast_type(TYPE_INT, 1));
                functionType->type.ret = ast_type(TYPE_INT, 1);

                ast_list_push(&lambda->lambda.params,
                              ast_param("foo", functionType, 1));

                lambda->lambda.body = call("foo", TYPE_INT);

                ast_list_push(&foo->fnDef.body->block.stmts,
                              ast_var_def("fn", false, NULL, lambda, 1));

                ast_list_push(&foo->fnDef.body->block.stmts, ast_int_lit(4, 1));
            }
            else
            {
                nested = ast_block(1);

                ast_list_push(&nested->block.stmts,
                              ast_var_def("foo", false, NULL, new_lambda(TYPE_INT, TYPE_INT), 1));

                ast_list_push(&nested->block.stmts, call("foo", TYPE_INT));

                ast_list_push(&foo->fnDef.body->block.stmts,
                              ast_if(ast_bool_lit(true, 1), nested, NULL, 1));

                ast_list_push(&foo->fnDef.body->block.stmts, ast_call("foo", 1));
            }
        }

        ast_list_push(&program->program.fns, foo);
    }

    ast_list_push(&body->block.stmts, ast_unit_lit(1));

    int actual = semantic_analyze(program);
    int failed = actual != expected;

    if (failed)
    {
        printf("FAIL %s: expected %d, got %d\n", name, expected, actual);
    }
    else
    {
        printf("PASS %s\n", name);
    }

    if (nested != NULL && nested->block.localSymtable != NULL)
    {
        symtable_free(nested->block.localSymtable);
        nested->block.localSymtable = NULL;
    }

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
    return failed;
}

int main(void)
{
    int failed = 0;

    failed += run_case("inner function shadowing", 0, 0);
    failed += run_case("inner wrong argument type", 1, 5);
    failed += run_case("local same name is not recursion", 2, 0);
    failed += run_case("local same name wrong argument", 3, 5);
    failed += run_case("global name shadowed in main", 4, 0);
    failed += run_case("real recursion still rejected", 5, 6);
    failed += run_case("lambda parameter shadows global", 6, 0);
    failed += run_case("shadowing limited to inner block", 7, 6);

    if (failed == 0)
    {
        printf("Semantic shadowing review tests passed\n");
        return 0;
    }

    printf("%d semantic shadowing tests failed\n", failed);
    return 1;
}