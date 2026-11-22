/**
 * @file test_semantic_review_error_codes.c
 * @brief Tests for semantic error codes
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Otestuj navratove kody IFJ26 pro nepovoleny return v lambde a dalsi semanticke chyby."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *bad_lambda_body(int kind)
{
    if (kind == 0)
    {
        return ast_return(ast_int_lit(1, 1), 1);
    }

    if (kind == 1)
    {
        return ast_if(ast_bool_lit(true, 1),
                      ast_return(ast_int_lit(1, 1), 1), NULL, 1);
    }

    if (kind == 2)
    {
        return ast_while(ast_bool_lit(true, 1),
                         ast_return(ast_int_lit(1, 1), 1), 1);
    }

    if (kind == 3 || kind == 10)
    {
        AstNode *loop = ast_for("i", 1);
        loop->forStmt.from = ast_int_lit(0, 1);
        loop->forStmt.to = ast_int_lit(5, 1);

        if (kind == 10)
        {
            loop->forStmt.step = ast_int_lit(0, 1);
            loop->forStmt.body = ast_unit_lit(1);
        }
        else
        {
            loop->forStmt.step = ast_int_lit(1, 1);
            loop->forStmt.body = ast_return(ast_int_lit(1, 1), 1);
        }

        return loop;
    }

    if (kind == 7)
    {
        return ast_call("missing", 1);
    }

    if (kind == 8)
    {
        AstNode *call = ast_call("readInt", 1);
        ast_list_push(&call->call.args, ast_int_lit(1, 1));
        return call;
    }

    if (kind == 9)
    {
        return ast_binary(PREC_PLUS,
                          ast_string_lit("x", 1),
                          ast_int_lit(1, 1), 1);
    }

    if (kind == 11)
    {
        return ast_assign("fixed", ast_int_lit(1, 1), 1);
    }

    return ast_int_lit(3, 1);
}

static int run_case(const char *name, int kind, int expected)
{
    AstNode *program = ast_program(1);

    AstNode *mainFn = ast_fn_def("main", true, 1);
    mainFn->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFn->fnDef.body = ast_unit_lit(1);
    ast_list_push(&program->program.fns, mainFn);

    AstNode *foo = ast_fn_def("foo", false, 1);
    AstNode *fooBlock = ast_block(1);
    AstNode *lambdaBlock = NULL;

    foo->fnDef.body = fooBlock;

    if (kind >= 4 && kind <= 6)
    {
        if (kind != 6)
        {
            foo->fnDef.retType = ast_type(TYPE_INT, 1);
        }

        AstNode *returnedValue = ast_int_lit(1, 1);

        if (kind == 5)
        {
            returnedValue = ast_string_lit("bad", 1);
        }

        ast_list_push(&fooBlock->block.stmts,
                      ast_return(returnedValue, 1));
    }
    else
    {
        foo->fnDef.retType = ast_type(TYPE_UNIT, 1);

        AstNode *lambda = ast_lambda(1);
        lambdaBlock = ast_block(1);
        lambda->lambda.body = lambdaBlock;

        if (kind == 11)
        {
            ast_list_push(&lambdaBlock->block.stmts,
                          ast_var_def("fixed", false, NULL,
                                      ast_int_lit(3, 1), 1));
        }

        ast_list_push(&lambdaBlock->block.stmts,
                      bad_lambda_body(kind));

        ast_list_push(&lambdaBlock->block.stmts,
                      ast_unit_lit(1));

        ast_list_push(&fooBlock->block.stmts,
                      ast_var_def("f", false, NULL, lambda, 1));

        ast_list_push(&fooBlock->block.stmts,
                      ast_unit_lit(1));
    }

    ast_list_push(&program->program.fns, foo);

    int actual = semantic_analyze(program);
    int failed = actual != expected;

    if (failed)
    {
        printf("FAIL %s: expected %d, got %d\n",
               name, expected, actual);
    }
    else
    {
        printf("PASS %s\n", name);
    }

    if (lambdaBlock != NULL &&
        lambdaBlock->block.localSymtable != NULL)
    {
        symtable_free(lambdaBlock->block.localSymtable);
        lambdaBlock->block.localSymtable = NULL;
    }

    if (fooBlock->block.localSymtable != NULL)
    {
        symtable_free(fooBlock->block.localSymtable);
        fooBlock->block.localSymtable = NULL;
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

    failed += run_case("lambda direct return forbidden", 0, 10);
    failed += run_case("lambda if return forbidden", 1, 10);
    failed += run_case("lambda while return forbidden", 2, 10);
    failed += run_case("lambda for return forbidden", 3, 10);

    failed += run_case("normal typed return valid", 4, 0);
    failed += run_case("normal wrong return type", 5, 6);
    failed += run_case("normal untyped return", 6, 6);

    failed += run_case("undefined call", 7, 3);
    failed += run_case("wrong function argument count", 8, 5);
    failed += run_case("bad expression type", 9, 6);
    failed += run_case("zero for step", 10, 10);
    failed += run_case("assign to immutable", 11, 7);

    if (failed == 0)
    {
        printf("Semantic error code review tests passed\n");
        return 0;
    }

    printf("%d semantic error code tests failed\n", failed);
    return 1;
}