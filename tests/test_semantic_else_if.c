/**
 * @file test_semantic_else_if.c
 * @brief Tests for semantic checking of else if branches
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vygeneruj testy pro semantickou kontrolu else if, vcetne podminek, typu, volani funkci, rozsahu platnosti a
// vnoreni."

#include "ast.h"
#include "semantic.h"

#include <stdio.h>

static AstNode *make_block(AstNode *statement)
{
    if (statement->kind == AST_BLOCK)
    {
        return statement;
    }

    AstNode *block = ast_block(1);
    ast_list_push(&block->block.stmts, statement);
    return block;
}

static AstNode *make_call(const char *name, AstNode *argument)
{
    AstNode *call = ast_call(name, 1);

    if (argument != NULL)
    {
        ast_list_push(&call->call.args, argument);
    }

    return call;
}

static AstNode *make_two_values(void)
{
    AstNode *block = ast_block(1);
    ast_list_push(&block->block.stmts, ast_var_def("x", false, NULL, ast_int_lit(1, 1), 1));
    ast_list_push(&block->block.stmts, ast_var_def("x", false, NULL, ast_int_lit(2, 1), 1));
    return block;
}

static AstNode *make_valid_local(void)
{
    AstNode *block = ast_block(1);
    ast_list_push(&block->block.stmts, ast_var_def("x", false, NULL, ast_int_lit(1, 1), 1));
    ast_list_push(&block->block.stmts, ast_id("x", 1));
    return block;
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
    else if (node->kind == AST_IF)
    {
        free_tables(node->ifStmt.thenBranch);
        free_tables(node->ifStmt.elseBranch);
    }
    else if (node->kind == AST_WHILE)
    {
        free_tables(node->whileStmt.body);
    }
}

static int run_case(const char *name, AstNode *condition, AstNode *statement, int depth, bool inferred, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);

    if (!inferred)
    {
        mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    }

    AstNode *branch = ast_if(condition, make_block(statement), make_block(ast_unit_lit(1)), 1);

    if (depth == 2)
    {
        branch = ast_if(ast_bool_lit(true, 1), make_block(ast_unit_lit(1)), branch, 1);
    }

    AstNode *outer = ast_if(ast_bool_lit(true, 1), make_block(ast_unit_lit(1)), branch, 1);
    mainFunction->fnDef.body = make_block(outer);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = 0;

    if (result != expected)
    {
        printf("FAIL %s: expected %d, got %d\n", name, expected, result);
        failed = 1;
    }
    else if (result == 0)
    {
        SymtableMember *member = symtable_get_member(program->program.globalSymtable, "main");

        if (member == NULL || member->func.returnType != TYPE_UNIT)
        {
            printf("FAIL %s: incorrect main return type\n", name);
            failed = 1;
        }
    }

    if (result == 0)
    {
        AstNode *current = outer->ifStmt.elseBranch;

        while (current != NULL && current->kind == AST_IF)
        {
            AstNode *body = current->ifStmt.thenBranch;

            if (body == NULL || body->kind != AST_BLOCK || body->block.localSymtable == NULL)
            {
                printf("FAIL %s: missing else if symbol table\n", name);
                failed = 1;
                break;
            }

            current = current->ifStmt.elseBranch;
        }
    }

    if (failed == 0)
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

    failed += run_case("valid else if", ast_bool_lit(true, 1), ast_unit_lit(1), 1, false, 0);
    failed += run_case("valid second else if", ast_bool_lit(true, 1), ast_unit_lit(1), 2, false, 0);
    failed += run_case("inferred else if unit", ast_bool_lit(true, 1), ast_unit_lit(1), 1, true, 0);
    failed += run_case("inferred second else if unit", ast_bool_lit(true, 1), ast_unit_lit(1), 2, true, 0);
    failed += run_case("numeric comparison condition", ast_binary(PREC_LESS, ast_int_lit(1, 1), ast_int_lit(2, 1), 1),
                       ast_unit_lit(1), 1, false, 0);
    failed += run_case("bad int condition", ast_int_lit(1, 1), ast_unit_lit(1), 1, false, 6);
    failed += run_case("bad string condition", ast_string_lit("x", 1), ast_unit_lit(1), 1, false, 6);
    failed += run_case("bad double condition", ast_double_lit(1.5, 1), ast_unit_lit(1), 1, false, 6);
    failed += run_case("unknown variable condition", ast_id("unknown", 1), ast_unit_lit(1), 1, false, 3);
    failed += run_case("bad binary condition", ast_binary(PREC_PLUS, ast_int_lit(1, 1), ast_string_lit("x", 1), 1),
                       ast_unit_lit(1), 1, false, 6);
    failed += run_case("bad function condition", make_call("readInt", NULL), ast_unit_lit(1), 1, false, 6);
    failed += run_case("unknown function condition", make_call("unknown", NULL), ast_unit_lit(1), 1, false, 3);
    failed += run_case("bad second condition", ast_int_lit(1, 1), ast_unit_lit(1), 2, false, 6);
    failed += run_case("unknown second condition", ast_id("missing", 1), ast_unit_lit(1), 2, false, 3);
    failed += run_case("invalid plus in else if", ast_bool_lit(true, 1),
                       ast_binary(PREC_PLUS, ast_int_lit(1, 1), ast_string_lit("x", 1), 1), 1, false, 6);
    failed += run_case("unknown id in else if", ast_bool_lit(true, 1), ast_id("missing", 1), 1, false, 3);
    failed += run_case("unknown function in else if", ast_bool_lit(true, 1), make_call("missing", NULL), 1, false, 3);
    failed += run_case("bad builtin count in else if", ast_bool_lit(true, 1), make_call("chr", NULL), 1, false, 5);
    failed += run_case("bad builtin type in else if", ast_bool_lit(true, 1), make_call("chr", ast_string_lit("x", 1)),
                       1, false, 5);
    failed += run_case("unknown assignment in else if", ast_bool_lit(true, 1),
                       ast_assign("unknown", ast_int_lit(1, 1), 1), 1, false, 7);
    failed += run_case("duplicate variable in else if", ast_bool_lit(true, 1), make_two_values(), 1, false, 4);
    failed += run_case("valid variable in else if", ast_bool_lit(true, 1),
                       ast_var_def("x", false, NULL, ast_int_lit(1, 1), 1), 1, false, 0);
    failed += run_case("valid local identifier in else if", ast_bool_lit(true, 1), make_valid_local(), 1, false, 0);
    failed +=
        run_case("valid print in else if", ast_bool_lit(true, 1), make_call("print", ast_int_lit(1, 1)), 1, false, 0);
    failed += run_case("invalid second else if body", ast_bool_lit(true, 1), ast_id("missing", 1), 2, false, 3);
    failed += run_case("bad inferred else if result", ast_bool_lit(true, 1), ast_int_lit(1, 1), 1, true, 6);
    failed += run_case("bad inferred second else if result", ast_bool_lit(true, 1), ast_int_lit(1, 1), 2, true, 6);

    if (failed == 0)
    {
        printf("Semantic else if tests passed\n");
        return 0;
    }

    printf("%d semantic else if tests failed\n", failed);
    return 1;
}