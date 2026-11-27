/**
 * @file test_semantic_if_unit.c
 * @brief Tests for inferred Unit type in if statements
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vygeneruj testy pro odvozovani Unit u funkci koncicich if, vcetne vnoreni, else, scope a doprednych volani"

#include "ast.h"
#include "semantic.h"

#include <stdio.h>

static AstNode *make_branch(int kind);

static AstNode *make_if(AstNode *thenBranch, AstNode *elseBranch)
{
    return ast_if(ast_bool_lit(true, 1), thenBranch, elseBranch, 1);
}

static AstNode *make_branch(int kind)
{
    AstNode *block = ast_block(1);

    if (kind == 0)
    {
        ast_list_push(&block->block.stmts, ast_unit_lit(1));
    }
    else if (kind == 1)
    {
        ast_list_push(&block->block.stmts, ast_int_lit(7, 1));
    }
    else if (kind == 2)
    {
        ast_list_push(&block->block.stmts, ast_double_lit(1.5, 1));
    }
    else if (kind == 3)
    {
        ast_list_push(&block->block.stmts, ast_string_lit("hi", 1));
    }
    else if (kind == 4)
    {
        ast_list_push(&block->block.stmts, ast_var_def("x", false, NULL, ast_unit_lit(1), 1));
    }
    else if (kind == 5)
    {
        AstNode *body = ast_block(1);
        ast_list_push(&body->block.stmts, ast_unit_lit(1));
        ast_list_push(&block->block.stmts, ast_while(ast_bool_lit(false, 1), body, 1));
    }
    else if (kind == 6)
    {
        ast_list_push(&block->block.stmts, ast_call("later", 1));
    }
    else if (kind == 7)
    {
        ast_list_push(&block->block.stmts, ast_bool_lit(true, 1));
    }
    else if (kind == 8)
    {
        ast_list_push(&block->block.stmts, ast_binary(PREC_PLUS, ast_int_lit(1, 1), ast_int_lit(2, 1), 1));
    }
    else if (kind == 9)
    {
        ast_list_push(&block->block.stmts, ast_var_def("x", false, NULL, ast_unit_lit(1), 1));
        ast_list_push(&block->block.stmts, ast_id("x", 1));
    }
    else if (kind == 10)
    {
        ast_list_push(&block->block.stmts, ast_var_def("x", false, NULL, ast_int_lit(1, 1), 1));
        ast_list_push(&block->block.stmts, ast_unit_lit(1));
    }
    else if (kind == 11)
    {
        ast_list_push(&block->block.stmts, make_if(make_branch(0), make_branch(4)));
    }
    else if (kind == 12)
    {
        ast_list_push(&block->block.stmts, make_if(make_branch(0), make_branch(1)));
    }
    else if (kind == 13)
    {
        ast_list_push(&block->block.stmts, make_if(make_branch(11), make_branch(0)));
    }
    else if (kind == 14)
    {
        AstNode *call = ast_call("print", 1);
        ast_list_push(&call->call.args, ast_int_lit(10, 1));
        ast_list_push(&block->block.stmts, call);
    }

    return block;
}

static void free_block_tables(AstNode *node)
{
    if (node == NULL)
    {
        return;
    }

    if (node->kind == AST_BLOCK)
    {
        for (size_t i = 0; i < node->block.stmts.count; i++)
        {
            free_block_tables(node->block.stmts.items[i]);
        }

        if (node->block.localSymtable != NULL)
        {
            symtable_free(node->block.localSymtable);
            node->block.localSymtable = NULL;
        }
    }
    else if (node->kind == AST_IF)
    {
        free_block_tables(node->ifStmt.thenBranch);
        free_block_tables(node->ifStmt.elseBranch);
    }
    else if (node->kind == AST_WHILE)
    {
        free_block_tables(node->whileStmt.body);
    }
}

static int run_case(const char *name, int thenKind, int elseKind, int laterKind, int mode, int expectedCode,
                    DataType expectedType)
{
    AstNode *program = ast_program(1);
    AstNode *function;

    if (mode == 1)
    {
        function = ast_fn_def("foo", false, 1);
    }
    else
    {
        function = ast_fn_def("main", true, 1);
    }

    if (mode == 2)
    {
        function->fnDef.retType = ast_type(TYPE_UNIT, 1);
    }

    AstNode *elseBranch = NULL;

    if (elseKind >= 0)
    {
        elseBranch = make_branch(elseKind);
    }

    function->fnDef.body = ast_block(1);
    ast_list_push(&function->fnDef.body->block.stmts, make_if(make_branch(thenKind), elseBranch));
    ast_list_push(&program->program.fns, function);

    if (mode == 1)
    {
        AstNode *mainFunction = ast_fn_def("main", true, 1);
        mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
        mainFunction->fnDef.body = ast_unit_lit(1);
        ast_list_push(&program->program.fns, mainFunction);
    }

    if (laterKind >= 0)
    {
        AstNode *later = ast_fn_def("later", false, 1);

        if (laterKind == 0)
        {
            later->fnDef.body = ast_unit_lit(1);
        }
        else
        {
            later->fnDef.body = ast_int_lit(3, 1);
        }

        ast_list_push(&program->program.fns, later);
    }

    int result = semantic_analyze(program);
    int failed = 0;

    if (result != expectedCode)
    {
        failed = 1;
        printf("FAIL %s: expected error %d, got %d\n", name, expectedCode, result);
    }
    else if (result == 0)
    {
        SymtableMember *member = symtable_get_member(program->program.globalSymtable, function->fnDef.name);

        if (member == NULL || member->func.returnType != expectedType)
        {
            failed = 1;
            printf("FAIL %s: expected return type %d\n", name, expectedType);
        }
    }

    if (failed == 0)
    {
        printf("PASS %s\n", name);
    }

    for (size_t i = 0; i < program->program.fns.count; i++)
    {
        free_block_tables(program->program.fns.items[i]->fnDef.body);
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

    failed += run_case("main both unit", 0, 0, -1, 0, 0, TYPE_UNIT);
    failed += run_case("main var unit and unit", 4, 0, -1, 0, 0, TYPE_UNIT);
    failed += run_case("main while and unit", 5, 0, -1, 0, 0, TYPE_UNIT);
    failed += run_case("main var unit and while", 4, 5, -1, 0, 0, TYPE_UNIT);
    failed += run_case("main unit without else", 0, -1, -1, 0, 0, TYPE_UNIT);
    failed += run_case("main var unit without else", 4, -1, -1, 0, 0, TYPE_UNIT);
    failed += run_case("main nested if", 11, 0, -1, 0, 0, TYPE_UNIT);
    failed += run_case("main double nested if", 11, 13, -1, 0, 0, TYPE_UNIT);
    failed += run_case("main local unit identifier", 9, 0, -1, 0, 0, TYPE_UNIT);
    failed += run_case("main unit after int val", 10, 0, -1, 0, 0, TYPE_UNIT);
    failed += run_case("main forward unit then unit", 6, 0, 0, 0, 0, TYPE_UNIT);
    failed += run_case("main unit then forward unit", 0, 6, 0, 0, 0, TYPE_UNIT);
    failed += run_case("main both forward unit", 6, 6, 0, 0, 0, TYPE_UNIT);
    failed += run_case("main builtin unit", 14, 0, -1, 0, 0, TYPE_UNIT);

    failed += run_case("main unit/int", 0, 1, -1, 0, 6, TYPE_NONE);
    failed += run_case("main int/unit", 1, 0, -1, 0, 6, TYPE_NONE);
    failed += run_case("main double/unit", 2, 0, -1, 0, 6, TYPE_NONE);
    failed += run_case("main string/unit", 3, 0, -1, 0, 6, TYPE_NONE);
    failed += run_case("main bool/unit", 7, 0, -1, 0, 6, TYPE_NONE);
    failed += run_case("main int/int", 1, 1, -1, 0, 6, TYPE_NONE);
    failed += run_case("main numeric expression/unit", 8, 0, -1, 0, 6, TYPE_NONE);
    failed += run_case("main int without else", 1, -1, -1, 0, 6, TYPE_NONE);
    failed += run_case("main nested mixed int", 12, 0, -1, 0, 6, TYPE_NONE);
    failed += run_case("main forward int/unit", 6, 0, 1, 0, 6, TYPE_NONE);
    failed += run_case("main unit/forward int", 0, 6, 1, 0, 6, TYPE_NONE);
    failed += run_case("main both forward int", 6, 6, 1, 0, 6, TYPE_NONE);

    failed += run_case("foo both unit", 0, 0, -1, 1, 0, TYPE_UNIT);
    failed += run_case("foo unit without else", 0, -1, -1, 1, 0, TYPE_UNIT);
    failed += run_case("foo unit/int", 0, 1, -1, 1, 6, TYPE_NONE);
    failed += run_case("foo nested if", 11, 0, -1, 1, 0, TYPE_UNIT);
    failed += run_case("foo forward unit", 6, 0, 0, 1, 0, TYPE_UNIT);
    failed += run_case("foo forward int", 6, 0, 1, 1, 6, TYPE_NONE);
    failed += run_case("foo bool/bool", 7, 7, -1, 1, 0, TYPE_BOOLEAN);

    failed += run_case("explicit main accepts values", 1, 3, -1, 2, 0, TYPE_UNIT);
    failed += run_case("explicit main with unit", 0, 0, -1, 2, 0, TYPE_UNIT);

    if (failed == 0)
    {
        printf("Semantic if inference tests passed\n");
        return 0;
    }

    printf("%d semantic if inference tests failed\n", failed);
    return 1;
}