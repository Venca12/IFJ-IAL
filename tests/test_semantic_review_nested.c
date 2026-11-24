/**
 * @file test_semantic_review_nested.c
 * @brief Regression checks for inferred nested lambda types
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Over typovou inferenci vnorenych lambda funkci a jejich volani."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *func_type(DataType arg, AstNode *result)
{
    AstNode *type = ast_type(TYPE_FUNC, 1);
    ast_list_push(&type->type.params, ast_type(arg, 1));
    type->type.ret = result;
    return type;
}

static AstNode *nested_lambda(DataType innerArg)
{
    AstNode *outer = ast_lambda(1);
    ast_list_push(&outer->lambda.params, ast_param("x", ast_type(TYPE_INT, 1), 1));

    AstNode *inner = ast_lambda(1);
    ast_list_push(&inner->lambda.params, ast_param("y", ast_type(innerArg, 1), 1));
    inner->lambda.body = ast_int_lit(42, 1);

    outer->lambda.body = inner;
    return outer;
}

static int run_case(const char *name, int kind, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFn = ast_fn_def("main", true, 1);

    mainFn->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFn->fnDef.body = ast_block(1);

    AstNode *block = mainFn->fnDef.body;
    ast_list_push(&program->program.fns, mainFn);

    AstNode *outerType = func_type(TYPE_INT, func_type(TYPE_INT, ast_type(TYPE_INT, 1)));
    DataType innerParameter = TYPE_INT;
    AstNode *declaredType = NULL;

    if (kind == 3)
    {
        innerParameter = TYPE_STRING;
    }

    if (kind == 1)
    {
        declaredType = outerType;
    }

    AstNode *f = nested_lambda(innerParameter);
    ast_list_push(&block->block.stmts, ast_var_def("f", false, declaredType, f, 1));

    if (kind == 2 || kind == 3)
    {
        ast_list_push(&block->block.stmts, ast_var_def("g", false, outerType, ast_id("f", 1), 1));
    }
    else
    {
        AstNode *call = ast_call("f", 1);
        ast_list_push(&call->call.args, ast_int_lit(1, 1));

        ast_list_push(&block->block.stmts, ast_var_def("g", false, NULL, call, 1));
    }

    if (kind != 3)
    {
        AstNode *call = ast_call("g", 1);
        ast_list_push(&call->call.args, ast_int_lit(2, 1));

        ast_list_push(&block->block.stmts, ast_var_def("result", false, NULL, call, 1));
    }

    ast_list_push(&block->block.stmts, ast_unit_lit(1));

    int actual = semantic_analyze(program);
    int failed = actual != expected;

    if (failed)
    {
        printf("FAIL %s: got %d, expected %d\n", name, actual, expected);
    }
    else
    {
        printf("PASS %s\n", name);
    }

    if (block->block.localSymtable != NULL)
    {
        symtable_free(block->block.localSymtable);
        block->block.localSymtable = NULL;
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

    failed += run_case("nested lambda inferred and called", 0, 0);
    failed += run_case("nested lambda typed and called", 1, 0);
    failed += run_case("nested lambda inferred typed alias", 2, 0);
    failed += run_case("nested lambda incompatible typed alias", 3, 6);

    if (failed == 0)
    {
        printf("Semantic nested lambda review tests passed\n");
        return 0;
    }

    printf("%d nested lambda review tests failed\n", failed);
    return 1;
}