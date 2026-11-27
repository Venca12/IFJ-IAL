/**
 * @file test_semantic_lambda_call.c
 * @brief Tests for calling function values stored in variables
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vytvor testy pro volani lambd ulozenych v promennych, argumenty, typy a scope."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *make_function_type(DataType param, DataType result, int hasParam)
{
    AstNode *type = ast_type(TYPE_FUNC, 1);

    if (hasParam)
    {
        ast_list_push(&type->type.params, ast_type(param, 1));
    }

    type->type.ret = ast_type(result, 1);
    return type;
}

static AstNode *make_lambda(int kind)
{
    AstNode *lambda = ast_lambda(1);

    if (kind != 4)
    {
        ast_list_push(&lambda->lambda.params, ast_param("x", ast_type(TYPE_INT, 1), 1));
    }

    if (kind == 1)
    {
        lambda->lambda.body = ast_double_lit(1.5, 1);
    }
    else if (kind == 2)
    {
        lambda->lambda.body = ast_string_lit("bad", 1);
    }
    else if (kind == 3)
    {
        lambda->lambda.body = ast_id("outside", 1);
    }
    else if (kind == 4)
    {
        lambda->lambda.body = ast_bool_lit(true, 1);
    }
    else
    {
        lambda->lambda.body = ast_binary(PREC_PLUS, ast_id("x", 1), ast_int_lit(1, 1), 1);
    }

    return lambda;
}

static AstNode *make_call(int kind, const char *name)
{
    AstNode *call = ast_call(name, 1);

    if (kind == 0)
    {
        ast_list_push(&call->call.args, ast_int_lit(3, 1));
    }
    else if (kind == 1)
    {
        ast_list_push(&call->call.args, ast_string_lit("wrong", 1));
    }
    else if (kind == 2)
    {
        ast_list_push(&call->call.args, ast_int_lit(1, 1));
        ast_list_push(&call->call.args, ast_int_lit(2, 1));
    }
    else if (kind == 3)
    {
        AstNode *inner = ast_call(name, 1);
        ast_list_push(&inner->call.args, ast_int_lit(3, 1));
        ast_list_push(&call->call.args, inner);
    }

    return call;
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

static int run_case(const char *name, int lambdaKind, int typed, int callKind, int location, int expectedError,
                    DataType expectedType)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);

    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_block(1);

    AstNode *body = mainFunction->fnDef.body;

    ast_list_push(&body->block.stmts, ast_var_def("outside", false, NULL, ast_int_lit(1, 1), 1));

    if (location != 4)
    {
        AstNode *type = NULL;

        if (typed)
        {
            DataType result = TYPE_INT;

            if (lambdaKind == 1)
            {
                result = TYPE_DOUBLE;
            }

            if (lambdaKind == 4)
            {
                result = TYPE_BOOLEAN;
            }

            type = make_function_type(TYPE_INT, result, lambdaKind != 4);
        }

        AstNode *definition = ast_var_def("f", location == 5, type, make_lambda(lambdaKind), 1);

        if (location == 3)
        {
            AstNode *thenBlock = ast_block(1);

            ast_list_push(&thenBlock->block.stmts, definition);
            ast_list_push(&body->block.stmts, ast_if(ast_bool_lit(true, 1), thenBlock, NULL, 1));
        }
        else
        {
            ast_list_push(&body->block.stmts, definition);
        }
    }
    else
    {
        ast_list_push(&body->block.stmts, ast_var_def("f", false, NULL, ast_int_lit(1, 1), 1));
    }

    AstNode *call = make_call(callKind, location == 6 ? "missing" : "f");

    if (location == 1)
    {
        call = ast_binary(PREC_PLUS, call, ast_int_lit(1, 1), 1);
    }

    ast_list_push(&body->block.stmts, ast_var_def("result", false, NULL, call, 1));
    ast_list_push(&body->block.stmts, ast_unit_lit(1));

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != expectedError;

    if (!failed && result == 0)
    {
        Symtable *table = body->block.localSymtable;
        SymtableMember *member = NULL;

        if (table != NULL)
        {
            member = symtable_get_member(table, "result");
        }

        failed = member == NULL || member->dataType != expectedType;
    }

    if (failed)
    {
        printf("FAIL %s: expected %d, got %d\n", name, expectedError, result);
    }
    else
    {
        printf("PASS %s\n", name);
    }

    free_tables(body);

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

    failed += run_case("typed Int lambda call", 0, 1, 0, 0, 0, TYPE_INT);
    failed += run_case("inferred Int lambda call", 0, 0, 0, 0, 0, TYPE_INT);
    failed += run_case("typed Double lambda call", 1, 1, 0, 0, 0, TYPE_DOUBLE);
    failed += run_case("inferred Double lambda call", 1, 0, 0, 0, 0, TYPE_DOUBLE);
    failed += run_case("zero argument lambda", 4, 1, 4, 0, 0, TYPE_BOOLEAN);
    failed += run_case("zero argument inferred lambda", 4, 0, 4, 0, 0, TYPE_BOOLEAN);
    failed += run_case("lambda call in expression", 0, 0, 0, 1, 0, TYPE_INT);
    failed += run_case("nested lambda calls", 0, 0, 3, 0, 0, TYPE_INT);
    failed += run_case("wrong argument type", 0, 1, 1, 0, 5, TYPE_NONE);
    failed += run_case("wrong argument count", 0, 1, 2, 0, 5, TYPE_NONE);
    failed += run_case("missing argument", 0, 1, 4, 0, 5, TYPE_NONE);
    failed += run_case("lambda out of scope", 0, 1, 0, 3, 3, TYPE_NONE);
    failed += run_case("integer variable is not callable", 0, 1, 0, 4, 3, TYPE_NONE);
    failed += run_case("undefined function", 0, 1, 0, 6, 3, TYPE_NONE);
    failed += run_case("mutable function variable", 0, 1, 0, 5, 0, TYPE_INT);
    failed += run_case("lambda returns String", 2, 0, 0, 0, 0, TYPE_STRING);
    failed += run_case("lambda cannot capture", 3, 0, 0, 0, 3, TYPE_NONE);

    if (failed == 0)
    {
        printf("Semantic lambda call tests passed\n");
        return 0;
    }

    printf("%d semantic lambda call tests failed\n", failed);
    return 1;
}