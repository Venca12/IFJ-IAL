/**
 * @file test_semantic_lambda_alias_inference.c
 * @brief Tests for inferred function value types
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy odvozovani funkcnich typu pri aliasu promenne a vysledku volani, vcetne chybnych argumentu."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *function_type(DataType parameter, DataType result, bool hasParameter)
{
    AstNode *type = ast_type(TYPE_FUNC, 1);

    if (hasParameter)
    {
        ast_list_push(&type->type.params, ast_type(parameter, 1));
    }

    type->type.ret = ast_type(result, 1);
    return type;
}

static AstNode *lambda_value(DataType parameter, DataType result, bool hasParameter)
{
    AstNode *lambda = ast_lambda(1);

    if (hasParameter)
    {
        ast_list_push(&lambda->lambda.params, ast_param("x", ast_type(parameter, 1), 1));
    }

    if (result == TYPE_BOOLEAN)
    {
        lambda->lambda.body = ast_bool_lit(true, 1);
    }
    else if (result == TYPE_DOUBLE)
    {
        lambda->lambda.body = ast_double_lit(3.0, 1);
    }
    else if (result == TYPE_STRING)
    {
        lambda->lambda.body = ast_string_lit("ok", 1);
    }
    else
    {
        lambda->lambda.body = ast_int_lit(3, 1);
    }

    return lambda;
}

static void add_factory(AstNode *program, const char *name, DataType parameter, DataType result)
{
    AstNode *factory = ast_fn_def(name, false, 1);
    factory->fnDef.retType = function_type(parameter, result, true);
    factory->fnDef.body = lambda_value(parameter, result, true);
    ast_list_push(&program->program.fns, factory);
}

static AstNode *call(const char *name, int mode)
{
    AstNode *result = ast_call(name, 1);

    if (mode == 0)
    {
        ast_list_push(&result->call.args, ast_int_lit(5, 1));
    }
    else if (mode == 1)
    {
        ast_list_push(&result->call.args, ast_string_lit("bad", 1));
    }
    else if (mode == 2)
    {
        ast_list_push(&result->call.args, ast_int_lit(1, 1));
        ast_list_push(&result->call.args, ast_int_lit(2, 1));
    }

    return result;
}

static int run_case(const char *name, int kind, int expected, DataType expectedType)
{
    AstNode *program = ast_program(1);
    AstNode *mainFn = ast_fn_def("main", true, 1);
    mainFn->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFn->fnDef.body = ast_block(1);
    AstNode *body = mainFn->fnDef.body;
    ast_list_push(&program->program.fns, mainFn);

    add_factory(program, "makeInt", TYPE_INT, TYPE_INT);
    add_factory(program, "makeString", TYPE_STRING, TYPE_STRING);

    if (kind == 11)
    {
        AstNode *apply = ast_fn_def("apply", false, 1);
        ast_list_push(&apply->fnDef.params, ast_param("f", function_type(TYPE_INT, TYPE_INT, true), 1));
        apply->fnDef.retType = ast_type(TYPE_INT, 1);
        apply->fnDef.body = ast_block(1);

        ast_list_push(&apply->fnDef.body->block.stmts, ast_var_def("g", false, NULL, ast_id("f", 1), 1));
        ast_list_push(&apply->fnDef.body->block.stmts, call("g", 0));
        ast_list_push(&program->program.fns, apply);
    }
    else
    {
        AstNode *initial = NULL;

        if (kind == 5 || kind == 6 || kind == 7)
        {
            initial = ast_call(kind == 7 ? "makeString" : "makeInt", 1);
        }
        else if (kind == 8)
        {
            initial = ast_id("makeInt", 1);
        }
        else if (kind == 9)
        {
            initial = ast_id("unknown", 1);
        }
        else if (kind == 10)
        {
            initial = ast_int_lit(4, 1);
        }
        else if (kind == 12)
        {
            AstNode *higher = ast_lambda(1);
            higher->lambda.body = lambda_value(TYPE_INT, TYPE_INT, true);

            AstNode *higherType = ast_type(TYPE_FUNC, 1);
            higherType->type.ret = function_type(TYPE_INT, TYPE_INT, true);

            ast_list_push(&body->block.stmts, ast_var_def("f", false, higherType, higher, 1));
            initial = ast_call("f", 1);
        }
        else
        {
            DataType resultType = TYPE_INT;
            bool hasParameter = true;

            if (kind == 3)
            {
                resultType = TYPE_DOUBLE;
            }

            if (kind == 4)
            {
                resultType = TYPE_BOOLEAN;
                hasParameter = false;
            }

            ast_list_push(&body->block.stmts,
                          ast_var_def("f", false, NULL, lambda_value(TYPE_INT, resultType, hasParameter), 1));
            initial = ast_id("f", 1);
        }

        ast_list_push(&body->block.stmts, ast_var_def("g", false, NULL, initial, 1));

        if (kind == 1)
        {
            ast_list_push(&body->block.stmts, ast_var_def("h", false, NULL, ast_id("g", 1), 1));
        }

        if (kind != 8 && kind != 9)
        {
            const char *target = kind == 1 ? "h" : "g";
            int callMode = 0;

            if (kind == 2 || kind == 6 || kind == 7)
            {
                callMode = 1;
            }
            else if (kind == 4)
            {
                callMode = 3;
            }
            else if (kind == 13)
            {
                callMode = 2;
            }

            ast_list_push(&body->block.stmts, ast_var_def("result", false, NULL, call(target, callMode), 1));
        }
    }

    ast_list_push(&body->block.stmts, ast_unit_lit(1));

    int actual = semantic_analyze(program);
    int failed = actual != expected;

    if (!failed && actual == 0 && expectedType != TYPE_NONE)
    {
        Symtable *table = body->block.localSymtable;
        SymtableMember *member = NULL;

        if (table != NULL)
        {
            member = symtable_get_member(table, "result");
        }

        failed = member == NULL || member->dataType != expectedType;
    }

    printf("%s %s: expected %d, got %d\n", failed ? "FAIL" : "PASS", name, expected, actual);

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
    return failed;
}

int main(void)
{
    int failed = 0;

    failed += run_case("inferred alias", 0, 0, TYPE_INT);
    failed += run_case("alias chain", 1, 0, TYPE_INT);
    failed += run_case("alias wrong argument", 2, 5, TYPE_NONE);
    failed += run_case("alias double result", 3, 0, TYPE_DOUBLE);
    failed += run_case("alias zero parameters", 4, 0, TYPE_BOOLEAN);
    failed += run_case("factory call alias", 5, 0, TYPE_INT);
    failed += run_case("factory alias wrong argument", 6, 5, TYPE_NONE);
    failed += run_case("factory string alias", 7, 0, TYPE_STRING);
    failed += run_case("named function without explicit type", 8, 3, TYPE_NONE);
    failed += run_case("unknown function value", 9, 3, TYPE_NONE);
    failed += run_case("nonfunction variable call", 10, 3, TYPE_NONE);
    failed += run_case("function parameter alias", 11, 0, TYPE_NONE);
    failed += run_case("higher order local call alias", 12, 0, TYPE_INT);
    failed += run_case("alias wrong argument count", 13, 5, TYPE_NONE);

    if (failed == 0)
    {
        printf("Semantic lambda alias inference tests passed\n");
        return 0;
    }

    printf("%d semantic lambda alias inference tests failed\n", failed);
    return 1;
}