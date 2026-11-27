/**
 * @file test_semantic_funexp.c
 * @brief Tests for function calls used in expressions
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy FUNEXP pro vnorena volani funkci ve vyrazech, typy argumentu a dopredna volani."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *call(const char *name, AstNode *argument)
{
    AstNode *result = ast_call(name, 1);

    if (argument != NULL)
    {
        ast_list_push(&result->call.args, argument);
    }

    return result;
}

static AstNode *make_expr(int kind)
{
    if (kind == 0)
        return ast_binary(PREC_PLUS, call("readInt", NULL), ast_int_lit(3, 1), 1);
    if (kind == 1)
        return ast_binary(PREC_STAR, call("readInt", NULL), ast_double_lit(1.5, 1), 1);
    if (kind == 2)
        return ast_binary(PREC_PLUS, call("chr", ast_int_lit(65, 1)), ast_string_lit("x", 1), 1);
    if (kind == 3)
        return call("strLength", call("chr", ast_int_lit(65, 1)));
    if (kind == 4)
        return call("toStr", ast_binary(PREC_PLUS, ast_int_lit(2, 1), call("readInt", NULL), 1));

    if (kind == 5)
    {
        AstNode *expr = ast_call("subStr", 1);

        ast_list_push(&expr->call.args, ast_string_lit("abcdef", 1));
        ast_list_push(&expr->call.args, ast_binary(PREC_PLUS, ast_int_lit(1, 1), ast_int_lit(1, 1), 1));
        ast_list_push(&expr->call.args, call("readInt", NULL));

        return expr;
    }

    if (kind == 6)
        return call("id", ast_binary(PREC_PLUS, ast_int_lit(2, 1), ast_int_lit(3, 1), 1));
    if (kind == 7)
        return call("takeDouble", ast_binary(PREC_PLUS, call("readInt", NULL), ast_int_lit(3, 1), 1));
    if (kind == 8)
        return call("readInt", ast_int_lit(1, 1));
    if (kind == 9)
        return call("chr", ast_string_lit("a", 1));
    if (kind == 10)
        return ast_binary(PREC_PLUS, call("chr", ast_string_lit("a", 1)), ast_int_lit(1, 1), 1);
    if (kind == 11)
        return ast_binary(PREC_PLUS, call("notExists", NULL), ast_int_lit(1, 1), 1);
    if (kind == 12)
        return call("id", ast_id("missing", 1));
    if (kind == 13)
        return call("id", ast_binary(PREC_PLUS, ast_string_lit("a", 1), ast_int_lit(1, 1), 1));
    if (kind == 14)
        return call("takeDouble", ast_string_lit("a", 1));
    if (kind == 15)
        return call("id", call("chr", ast_int_lit(65, 1)));
    if (kind == 16)
        return ast_binary(PREC_GREATER, call("readInt", NULL), ast_int_lit(0, 1), 1);
    if (kind == 17)
        return ast_unary(PREC_NOT, call("readBoolean", NULL), 1);
    if (kind == 18)
        return ast_binary(PREC_AND, call("readBoolean", NULL), call("readBoolean", NULL), 1);
    if (kind == 19)
        return call("id", call("readInt", NULL));
    if (kind == 20)
        return ast_binary(PREC_DIVIDE, call("readInt", NULL), ast_int_lit(2, 1), 1);
    if (kind == 21)
        return ast_binary(PREC_AND, call("readInt", NULL), ast_bool_lit(true, 1), 1);
    if (kind == 22)
        return call("print", ast_binary(PREC_PLUS, call("readInt", NULL), ast_int_lit(1, 1), 1));
    if (kind == 23)
        return call("id", ast_binary(PREC_PLUS, call("readInt", NULL), call("readInt", NULL), 1));
    if (kind == 24)
        return call("id", call("later", NULL));
    if (kind == 25)
        return ast_binary(PREC_PLUS, call("later", NULL), ast_int_lit(1, 1), 1);
    if (kind == 26)
        return call("print", call("later", NULL));

    return ast_unit_lit(1);
}

static int run_case(const char *name, int kind, int expectedError, DataType expectedType)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);

    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_block(1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, NULL, make_expr(kind), 1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_unit_lit(1));
    ast_list_push(&program->program.fns, mainFunction);

    AstNode *id = ast_fn_def("id", false, 1);

    id->fnDef.retType = ast_type(TYPE_INT, 1);
    ast_list_push(&id->fnDef.params, ast_param("value", ast_type(TYPE_INT, 1), 1));
    id->fnDef.body = ast_id("value", 1);
    ast_list_push(&program->program.fns, id);

    AstNode *takeDouble = ast_fn_def("takeDouble", false, 1);

    takeDouble->fnDef.retType = ast_type(TYPE_DOUBLE, 1);
    ast_list_push(&takeDouble->fnDef.params, ast_param("value", ast_type(TYPE_DOUBLE, 1), 1));
    takeDouble->fnDef.body = ast_id("value", 1);
    ast_list_push(&program->program.fns, takeDouble);

    AstNode *later = ast_fn_def("later", false, 1);

    later->fnDef.body = ast_int_lit(4, 1);
    ast_list_push(&program->program.fns, later);

    int result = semantic_analyze(program);
    int failed = result != expectedError;

    if (!failed && result == 0)
    {
        Symtable *table = mainFunction->fnDef.body->block.localSymtable;

        if (table == NULL)
        {
            failed = 1;
        }
        else
        {
            SymtableMember *member = symtable_get_member(table, "x");
            failed = member == NULL || member->dataType != expectedType;
        }
    }

    if (failed)
    {
        printf("FAIL %s: expected error %d, got %d\n", name, expectedError, result);
    }
    else
    {
        printf("PASS %s\n", name);
    }

    if (mainFunction->fnDef.body->block.localSymtable != NULL)
    {
        symtable_free(mainFunction->fnDef.body->block.localSymtable);
        mainFunction->fnDef.body->block.localSymtable = NULL;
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

    failed += run_case("call in addition", 0, 0, TYPE_INT);
    failed += run_case("call in multiplication", 1, 0, TYPE_DOUBLE);
    failed += run_case("call in string concatenation", 2, 0, TYPE_STRING);
    failed += run_case("nested calls", 3, 0, TYPE_INT);
    failed += run_case("expression as argument", 4, 0, TYPE_STRING);
    failed += run_case("three expression arguments", 5, 0, TYPE_STRING);
    failed += run_case("user function with expression", 6, 0, TYPE_INT);
    failed += run_case("int to double argument", 7, 0, TYPE_DOUBLE);
    failed += run_case("wrong builtin argument count", 8, 5, TYPE_NONE);
    failed += run_case("wrong builtin argument type", 9, 5, TYPE_NONE);
    failed += run_case("invalid inner call", 10, 5, TYPE_NONE);
    failed += run_case("unknown nested function", 11, 3, TYPE_NONE);
    failed += run_case("unknown nested identifier", 12, 3, TYPE_NONE);
    failed += run_case("bad argument expression", 13, 6, TYPE_NONE);
    failed += run_case("wrong user function argument", 14, 5, TYPE_NONE);
    failed += run_case("wrong nested function argument", 15, 5, TYPE_NONE);
    failed += run_case("call in comparison", 16, 0, TYPE_BOOLEAN);
    failed += run_case("call in logical not", 17, 0, TYPE_BOOLEAN);
    failed += run_case("calls in logical and", 18, 0, TYPE_BOOLEAN);
    failed += run_case("nested user and builtin", 19, 0, TYPE_INT);
    failed += run_case("call in division", 20, 0, TYPE_INT);
    failed += run_case("wrong boolean operand", 21, 6, TYPE_NONE);
    failed += run_case("print expression argument", 22, 0, TYPE_UNIT);
    failed += run_case("two calls in argument", 23, 0, TYPE_INT);
    failed += run_case("forward inferred nested call", 24, 0, TYPE_INT);
    failed += run_case("forward inferred binary call", 25, 0, TYPE_INT);
    failed += run_case("print forward inferred call", 26, 0, TYPE_UNIT);

    if (failed == 0)
    {
        printf("Semantic FUNEXP tests passed\n");
        return 0;
    }

    printf("%d semantic FUNEXP tests failed\n", failed);
    return 1;
}