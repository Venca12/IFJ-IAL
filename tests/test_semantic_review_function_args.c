/**
 * @file test_semantic_review_function_args.c
 * @brief Checks error codes for lambda arguments
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Otestuj navratove kody pri predavani anonymnich funkci jako argumentu globalni a lokalni funkce."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *callback_type(void)
{
    AstNode *type = ast_type(TYPE_FUNC, 1);
    ast_list_push(&type->type.params, ast_type(TYPE_INT, 1));
    type->type.ret = ast_type(TYPE_INT, 1);
    return type;
}

static AstNode *callback_value(int scenario)
{
    AstNode *lambda = ast_lambda(1);
    DataType param = TYPE_INT;
    if (scenario == 1)
        param = TYPE_STRING;
    ast_list_push(&lambda->lambda.params, ast_param("x", ast_type(param, 1), 1));
    if (scenario == 4)
        lambda->lambda.body = ast_binary(PREC_PLUS, ast_string_lit("bad", 1), ast_int_lit(1, 1), 1);
    else if (scenario == 2)
        lambda->lambda.body = ast_string_lit("bad", 1);
    else if (scenario == 3)
        lambda->lambda.body = ast_return(ast_int_lit(1, 1), 1);
    else
        lambda->lambda.body = ast_int_lit(1, 1);
    return lambda;
}

static int run_case(const char *label, bool local, int scenario, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFn = ast_fn_def("main", true, 1);
    mainFn->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFn->fnDef.body = ast_block(1);
    ast_list_push(&program->program.fns, mainFn);
    AstNode *block = mainFn->fnDef.body;

    if (local)
    {
        AstNode *outer = ast_lambda(1);
        ast_list_push(&outer->lambda.params, ast_param("f", callback_type(), 1));
        outer->lambda.body = ast_unit_lit(1);
        ast_list_push(&block->block.stmts, ast_var_def("accept", false, NULL, outer, 1));
    }
    else
    {
        AstNode *fn = ast_fn_def("accept", false, 1);
        ast_list_push(&fn->fnDef.params, ast_param("f", callback_type(), 1));
        fn->fnDef.retType = ast_type(TYPE_UNIT, 1);
        fn->fnDef.body = ast_unit_lit(1);
        ast_list_push(&program->program.fns, fn);
    }

    AstNode *call = ast_call("accept", 1);
    ast_list_push(&call->call.args, callback_value(scenario));
    ast_list_push(&block->block.stmts, call);
    ast_list_push(&block->block.stmts, ast_unit_lit(1));
    int actual = semantic_analyze(program);
    printf("%s %s: expected %d, got %d\n", actual == expected ? "PASS" : "FAIL", label, expected, actual);
    if (block->block.localSymtable != NULL)
        symtable_free(block->block.localSymtable);
    if (program->program.globalSymtable != NULL)
        symtable_free(program->program.globalSymtable);
    ast_free_all();
    return actual != expected;
}

int main(void)
{
    int failed = 0;
    failed += run_case("global matching lambda", false, 0, 0);
    failed += run_case("global wrong param", false, 1, 5);
    failed += run_case("global wrong return", false, 2, 5);
    failed += run_case("global bad expression in lambda", false, 4, 6);
    failed += run_case("local matching lambda", true, 0, 0);
    failed += run_case("local wrong param", true, 1, 5);
    failed += run_case("local wrong return", true, 2, 5);
    failed += run_case("local bad expression in lambda", true, 4, 6);
    return failed != 0;
}
