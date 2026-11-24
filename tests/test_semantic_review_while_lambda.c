/**
 * @file test_semantic_review_while_lambda.c
 * @brief Tests for one-line while bodies with lambdas and CONTROL
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Otestuj semantiku jednoradkovych while vetvi s volanim lambd, for, if a chybovymi navraty."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *make_lambda(void)
{
    AstNode *lambda = ast_lambda(1);
    ast_list_push(&lambda->lambda.params, ast_param("x", ast_type(TYPE_INT, 1), 1));
    lambda->lambda.body = ast_int_lit(2, 1);
    return lambda;
}

static AstNode *call(const char *name, int kind)
{
    AstNode *node = ast_call(name, 1);

    if (kind == 0)
    {
        ast_list_push(&node->call.args, ast_int_lit(1, 1));
    }
    else if (kind == 1)
    {
        ast_list_push(&node->call.args, ast_string_lit("bad", 1));
    }
    else if (kind == 2)
    {
        ast_list_push(&node->call.args, ast_int_lit(1, 1));
        ast_list_push(&node->call.args, ast_int_lit(2, 1));
    }

    return node;
}

static int run_case(const char *name, int kind, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFn = ast_fn_def("main", true, 1);

    mainFn->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFn->fnDef.body = ast_block(1);

    AstNode *mainBody = mainFn->fnDef.body;

    ast_list_push(&program->program.fns, mainFn);
    ast_list_push(&mainBody->block.stmts,
                  ast_var_def("fn", false, NULL, make_lambda(), 1));

    AstNode *whileBody = NULL;
    AstNode *nestedBlock = NULL;
    AstNode *lambdaBlock = NULL;
    AstNode *statement = NULL;

    if (kind <= 4)
    {
        const char *target = "fn";
        int arg = 1;

        if (kind == 3)
        {
            target = "unknown";
        }

        if (kind == 0 || kind == 3)
        {
            arg = 0;
        }
        else if (kind == 2)
        {
            arg = 2;
        }
        else if (kind == 4)
        {
            arg = 3;
        }

        whileBody = call(target, arg);
        statement = ast_while(ast_bool_lit(kind != 4, 1), whileBody, 1);
    }
    else if (kind == 5)
    {
        whileBody = ast_assign("fn", make_lambda(), 1);
        statement = ast_while(ast_bool_lit(true, 1), whileBody, 1);
    }
    else if (kind == 6)
    {
        whileBody = ast_binary(PREC_PLUS,
                               ast_string_lit("bad", 1),
                               ast_int_lit(1, 1), 1);

        statement = ast_while(ast_bool_lit(true, 1), whileBody, 1);
    }
    else if (kind == 7)
    {
        whileBody = call("fn", 1);

        statement = ast_if(
            ast_bool_lit(true, 1),
            ast_while(ast_bool_lit(true, 1), whileBody, 1),
            NULL, 1);
    }
    else if (kind == 8)
    {
        whileBody = call("fn", 1);

        AstNode *loop = ast_for("i", 1);
        loop->forStmt.from = ast_int_lit(1, 1);
        loop->forStmt.to = ast_int_lit(3, 1);
        loop->forStmt.inclusive = true;
        loop->forStmt.body = ast_while(ast_bool_lit(true, 1), whileBody, 1);

        statement = loop;
    }
    else if (kind == 9 || kind == 10)
    {
        AstNode *lambda = ast_lambda(1);
        lambdaBlock = ast_block(1);
        lambda->lambda.body = lambdaBlock;

        if (kind == 9)
        {
            whileBody = call("missing", 0);
        }
        else
        {
            whileBody = ast_return(ast_int_lit(1, 1), 1);
        }

        ast_list_push(&lambdaBlock->block.stmts,
                      ast_while(ast_bool_lit(true, 1), whileBody, 1));

        ast_list_push(&lambdaBlock->block.stmts, ast_int_lit(4, 1));

        statement = ast_var_def("local", false, NULL, lambda, 1);
    }
    else if (kind == 11)
    {
        whileBody = ast_var_def("temp", false, NULL, make_lambda(), 1);
        statement = ast_while(ast_bool_lit(true, 1), whileBody, 1);
    }
    else if (kind == 12)
    {
        whileBody = ast_var_def("fn", false, NULL, make_lambda(), 1);
        statement = ast_while(ast_bool_lit(true, 1), whileBody, 1);
    }
    else if (kind == 13)
    {
        nestedBlock = ast_block(1);

        ast_list_push(&nestedBlock->block.stmts, call("fn", 1));

        statement = ast_while(ast_bool_lit(true, 1), nestedBlock, 1);
    }
    else
    {
        whileBody = call("fn", 1);

        statement = ast_while(
            ast_bool_lit(true, 1),
            ast_while(ast_bool_lit(true, 1), whileBody, 1), 1);
    }

    ast_list_push(&mainBody->block.stmts, statement);

    if (kind == 11)
    {
        ast_list_push(&mainBody->block.stmts, call("temp", 0));
    }
    else if (kind == 12)
    {
        ast_list_push(&mainBody->block.stmts, call("fn", 1));
    }

    ast_list_push(&mainBody->block.stmts, ast_unit_lit(1));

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

    if (nestedBlock != NULL && nestedBlock->block.localSymtable != NULL)
    {
        symtable_free(nestedBlock->block.localSymtable);
        nestedBlock->block.localSymtable = NULL;
    }

    if (lambdaBlock != NULL && lambdaBlock->block.localSymtable != NULL)
    {
        symtable_free(lambdaBlock->block.localSymtable);
        lambdaBlock->block.localSymtable = NULL;
    }

    if (mainBody->block.localSymtable != NULL)
    {
        symtable_free(mainBody->block.localSymtable);
        mainBody->block.localSymtable = NULL;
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

    failed += run_case("while lambda call valid", 0, 0);
    failed += run_case("while lambda wrong argument", 1, 5);
    failed += run_case("while lambda too many arguments", 2, 5);
    failed += run_case("while unknown function", 3, 3);
    failed += run_case("while false still checks body", 4, 5);
    failed += run_case("while assignment to val", 5, 7);
    failed += run_case("while invalid arithmetic", 6, 6);
    failed += run_case("if with while invalid lambda call", 7, 5);
    failed += run_case("for with while invalid lambda call", 8, 5);
    failed += run_case("lambda with while unknown call", 9, 3);
    failed += run_case("lambda while return forbidden", 10, 10);
    failed += run_case("while local var out of scope", 11, 3);
    failed += run_case("while shadow does not escape", 12, 5);
    failed += run_case("while block still checks errors", 13, 5);
    failed += run_case("nested while wrong lambda call", 14, 5);

    if (failed == 0)
    {
        printf("Semantic while lambda review tests passed\n");
        return 0;
    }

    printf("%d semantic while lambda review tests failed\n", failed);
    return 1;
}