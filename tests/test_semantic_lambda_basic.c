/**
 * @file test_semantic_lambda_basic.c
 * @brief Tests for basic semantic checking of lambdas
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro parametry a tela lambda funkci, typy, return, scope a dopredna volani v IFJ26."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *make_lambda(int kind)
{
    AstNode *lambda = ast_lambda(1);

    if (kind != 9)
    {
        ast_list_push(&lambda->lambda.params, ast_param("x", ast_type(TYPE_INT, 1), 1));
    }

    if (kind == 8)
    {
        ast_list_push(&lambda->lambda.params, ast_param("x", ast_type(TYPE_INT, 1), 1));
    }

    if (kind == 0 || kind == 8)
    {
        lambda->lambda.body = ast_binary(PREC_PLUS, ast_id("x", 1), ast_int_lit(1, 1), 1);
    }
    else if (kind == 1)
    {
        lambda->lambda.body = ast_id("missing", 1);
    }
    else if (kind == 2)
    {
        lambda->lambda.body = ast_id("outside", 1);
    }
    else if (kind == 3)
    {
        lambda->lambda.body = ast_block(1);
        ast_list_push(&lambda->lambda.body->block.stmts, ast_return(ast_int_lit(1, 1), 1));
    }
    else if (kind == 4)
    {
        lambda->lambda.body = ast_block(1);
        ast_list_push(&lambda->lambda.body->block.stmts,
                      ast_var_def("y", false, NULL, ast_binary(PREC_PLUS, ast_id("x", 1), ast_int_lit(1, 1), 1), 1));
        ast_list_push(&lambda->lambda.body->block.stmts, ast_id("y", 1));
    }
    else if (kind == 5)
    {
        lambda->lambda.body = ast_double_lit(1.5, 1);
    }
    else if (kind == 6)
    {
        lambda->lambda.body = ast_binary(PREC_GREATER, ast_id("x", 1), ast_int_lit(0, 1), 1);
    }
    else if (kind == 7)
    {
        lambda->lambda.body = ast_call("later", 1);
    }
    else if (kind == 9)
    {
        lambda->lambda.body = ast_unit_lit(1);
    }
    else if (kind == 10)
    {
        lambda->lambda.body = ast_block(1);
        ast_list_push(&lambda->lambda.body->block.stmts,
                      ast_if(ast_bool_lit(true, 1), ast_return(ast_int_lit(1, 1), 1), ast_int_lit(2, 1), 1));
    }
    else if (kind == 11)
    {
        lambda->lambda.body = ast_block(1);
        ast_list_push(&lambda->lambda.body->block.stmts, ast_var_def("y", true, NULL, ast_int_lit(1, 1), 1));
        ast_list_push(&lambda->lambda.body->block.stmts, ast_assign("y", ast_string_lit("bad", 1), 1));
    }
    else if (kind == 12)
    {
        lambda->lambda.body = ast_block(1);
        ast_list_push(&lambda->lambda.body->block.stmts, ast_var_def("y", false, NULL, ast_id("outside", 1), 1));
        ast_list_push(&lambda->lambda.body->block.stmts, ast_id("y", 1));
    }
    else if (kind == 13)
    {
        lambda->lambda.body = ast_binary(PREC_PLUS, ast_id("x", 1), ast_string_lit("bad", 1), 1);
    }
    else if (kind == 14)
    {
        lambda->lambda.body = ast_block(1);
        ast_list_push(&lambda->lambda.body->block.stmts, ast_var_def("y", false, NULL, ast_int_lit(1, 1), 1));
    }

    return lambda;
}

static void free_tables(AstNode *node)
{
    if (node == NULL)
    {
        return;
    }

    if (node->kind == AST_BLOCK)
    {
        for (size_t i = 0; i < node->block.stmts.count; i++)
        {
            free_tables(node->block.stmts.items[i]);
        }

        if (node->block.localSymtable != NULL)
        {
            symtable_free(node->block.localSymtable);
            node->block.localSymtable = NULL;
        }
    }
    else if (node->kind == AST_VAR_DEF)
    {
        free_tables(node->varDef.init);
    }
    else if (node->kind == AST_LAMBDA)
    {
        free_tables(node->lambda.body);
    }
    else if (node->kind == AST_IF)
    {
        free_tables(node->ifStmt.thenBranch);
        free_tables(node->ifStmt.elseBranch);
    }
}

static int run_case(const char *name, int kind, int expectedParams, DataType expectedParamType,
                    DataType expectedResultType, int expectedError)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);

    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_block(1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("outside", false, NULL, ast_int_lit(5, 1), 1));

    AstNode *lambda = make_lambda(kind);
    AstNode *type = NULL;

    if (expectedParams >= 0)
    {
        type = ast_type(TYPE_FUNC, 1);

        for (int i = 0; i < expectedParams; i++)
        {
            ast_list_push(&type->type.params, ast_type(expectedParamType, 1));
        }

        type->type.ret = ast_type(expectedResultType, 1);
    }

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("fn", false, type, lambda, 1));
    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_unit_lit(1));
    ast_list_push(&program->program.fns, mainFunction);

    AstNode *later = ast_fn_def("later", false, 1);
    later->fnDef.body = ast_int_lit(4, 1);
    ast_list_push(&program->program.fns, later);

    int result = semantic_analyze(program);
    int failed = result != expectedError;

    if (!failed && result == 0)
    {
        Symtable *table = mainFunction->fnDef.body->block.localSymtable;
        SymtableMember *member = NULL;

        if (table != NULL)
        {
            member = symtable_get_member(table, "fn");
        }

        failed = member == NULL || member->dataType != TYPE_FUNC;
    }

    if (failed)
    {
        printf("FAIL %s: expected error %d, got %d\n", name, expectedError, result);
    }
    else
    {
        printf("PASS %s\n", name);
    }

    free_tables(mainFunction->fnDef.body);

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

    failed += run_case("inferred lambda", 0, -1, TYPE_NONE, TYPE_NONE, 0);
    failed += run_case("typed lambda", 0, 1, TYPE_INT, TYPE_INT, 0);
    failed += run_case("lambda parameter count mismatch", 0, 0, TYPE_NONE, TYPE_INT, 6);
    failed += run_case("lambda parameter type mismatch", 0, 1, TYPE_DOUBLE, TYPE_INT, 6);
    failed += run_case("lambda result mismatch", 0, 1, TYPE_INT, TYPE_STRING, 6);
    failed += run_case("lambda return int to double", 0, 1, TYPE_INT, TYPE_DOUBLE, 0);
    failed += run_case("unknown inside lambda", 1, -1, TYPE_NONE, TYPE_NONE, 3);
    failed += run_case("lambda cannot capture", 2, -1, TYPE_NONE, TYPE_NONE, 3);
    failed += run_case("return in lambda", 3, -1, TYPE_NONE, TYPE_NONE, 10);
    failed += run_case("lambda block with local var", 4, 1, TYPE_INT, TYPE_INT, 0);
    failed += run_case("lambda returns double", 5, 1, TYPE_INT, TYPE_DOUBLE, 0);
    failed += run_case("lambda returns boolean", 6, 1, TYPE_INT, TYPE_BOOLEAN, 0);
    failed += run_case("lambda calls forward function", 7, 1, TYPE_INT, TYPE_INT, 0);
    failed += run_case("duplicate lambda parameter", 8, -1, TYPE_NONE, TYPE_NONE, 4);
    failed += run_case("zero argument unit lambda", 9, 0, TYPE_NONE, TYPE_UNIT, 0);
    failed += run_case("return in lambda if", 10, -1, TYPE_NONE, TYPE_NONE, 10);
    failed += run_case("bad assignment in lambda", 11, -1, TYPE_NONE, TYPE_NONE, 6);
    failed += run_case("lambda block cannot capture", 12, -1, TYPE_NONE, TYPE_NONE, 3);
    failed += run_case("invalid lambda expression", 13, -1, TYPE_NONE, TYPE_NONE, 6);
    failed += run_case("lambda block ends with unit", 14, 1, TYPE_INT, TYPE_UNIT, 0);

    if (failed == 0)
    {
        printf("Semantic lambda basic tests passed\n");
        return 0;
    }

    printf("%d semantic lambda basic tests failed\n", failed);
    return 1;
}