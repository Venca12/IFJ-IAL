/**
 * @file test_semantic_final_audit.c
 * @brief Regression tests for CONTROL and LAMBDAS integration
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Otestuj funkcni hodnoty v if vyrazech a samostatne lambda vyrazy, vcetne chybovych kodu."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *function_type(DataType argument)
{
    AstNode *type = ast_type(TYPE_FUNC, 1);
    ast_list_push(&type->type.params, ast_type(argument, 1));
    type->type.ret = ast_type(TYPE_INT, 1);
    return type;
}

static AstNode *lambda_value(DataType argument, int body)
{
    AstNode *lambda = ast_lambda(1);
    ast_list_push(&lambda->lambda.params, ast_param("x", ast_type(argument, 1), 1));

    if (body == 1)
    {
        lambda->lambda.body = ast_id("undefined", 1);
    }
    else if (body == 2)
    {
        lambda->lambda.body = ast_block(1);
        ast_list_push(&lambda->lambda.body->block.stmts,
                      ast_return(ast_int_lit(1, 1), 1));
    }
    else if (body == 3)
    {
        lambda->lambda.body = ast_binary(PREC_PLUS, ast_string_lit("x", 1), ast_int_lit(1, 1), 1);
    }
    else
    {
        lambda->lambda.body = ast_int_lit(1, 1);
    }

    return lambda;
}

static AstNode *if_value(int kind)
{
    DataType rightArgument = TYPE_INT;
    int body = 0;
    AstNode *condition = ast_bool_lit(true, 1);

    if (kind == 2 || kind == 4)
    {
        rightArgument = TYPE_STRING;
    }

    if (kind == 10)
    {
        condition = ast_int_lit(3, 1);
    }

    if (kind == 11)
    {
        body = 3;
    }

    AstNode *right = NULL;

    if (kind != 12)
    {
        right = lambda_value(rightArgument, body);
    }

    if (kind == 9)
    {
        right = ast_if(ast_bool_lit(false, 1),
                       lambda_value(TYPE_INT, 0),
                       lambda_value(TYPE_INT, 0), 1);
    }

    if (kind == 8)
    {
        AstNode *block = ast_block(1);
        ast_list_push(&block->block.stmts,
                      ast_var_def("callback", false, NULL, lambda_value(TYPE_INT, 0), 1));
        ast_list_push(&block->block.stmts, ast_id("callback", 1));
        right = block;
    }

    return ast_if(condition, lambda_value(TYPE_INT, 0), right, 1);
}

static int run_case(const char *label, int kind, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);
    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_block(1);
    ast_list_push(&program->program.fns, mainFunction);

    AstNode *foo = NULL;

    if (kind <= 2)
    {
        foo = ast_fn_def("foo", false, 1);
        foo->fnDef.retType = function_type(TYPE_INT);

        if (kind == 0)
        {
            foo->fnDef.body = ast_block(1);
            AstNode *branches = ast_if(ast_bool_lit(true, 1),
                                       ast_return(lambda_value(TYPE_INT, 0), 1),
                                       ast_return(lambda_value(TYPE_INT, 0), 1), 1);
            ast_list_push(&foo->fnDef.body->block.stmts, branches);
        }
        else
        {
            foo->fnDef.body = if_value(kind);
        }

        ast_list_push(&program->program.fns, foo);
    }
    else if ((kind >= 3 && kind <= 4) || kind >= 8)
    {
        ast_list_push(&mainFunction->fnDef.body->block.stmts,
                      ast_var_def("f", false, function_type(TYPE_INT), if_value(kind), 1));
    }
    else
    {
        int body = 0;
        if (kind == 5) body = 1;
        if (kind == 6) body = 2;
        ast_list_push(&mainFunction->fnDef.body->block.stmts, lambda_value(TYPE_INT, body));
    }

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_unit_lit(1));
    int actual = semantic_analyze(program);
    printf("%s %s: expected %d, got %d\n", actual == expected ? "PASS" : "FAIL", label, expected, actual);

    if (foo != NULL && foo->fnDef.body != NULL && foo->fnDef.body->kind == AST_BLOCK &&
        foo->fnDef.body->block.localSymtable != NULL)
    {
        symtable_free(foo->fnDef.body->block.localSymtable);
    }
    if (mainFunction->fnDef.body->block.localSymtable != NULL)
    {
        symtable_free(mainFunction->fnDef.body->block.localSymtable);
    }
    if (program->program.globalSymtable != NULL)
    {
        symtable_free(program->program.globalSymtable);
    }
    ast_free_all();
    return actual != expected;
}

int main(void)
{
    int failures = 0;
    failures += run_case("return from both if branches", 0, 0);
    failures += run_case("function returning if expression", 1, 0);
    failures += run_case("wrong function type in if result", 2, 6);
    failures += run_case("typed function initialized by if", 3, 0);
    failures += run_case("wrong typed function initialized by if", 4, 6);
    failures += run_case("standalone lambda undefined identifier", 5, 3);
    failures += run_case("standalone lambda with forbidden return", 6, 10);
    failures += run_case("standalone lambda valid", 7, 0);
    failures += run_case("if branch uses local function", 8, 0);
    failures += run_case("nested if returns function", 9, 0);
    failures += run_case("if function value with invalid condition", 10, 6);
    failures += run_case("if lambda has invalid expression", 11, 6);
    failures += run_case("if function value without else", 12, 6);

    if (failures == 0)
    {
        printf("Semantic final audit tests passed\n");
    }

    return failures != 0;
}
