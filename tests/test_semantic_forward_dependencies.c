/**
 * @file test_semantic_forward_dependencies.c
 * @brief Tests for forward function calls with inferred return types
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vygeneruj regresni testy pro dopredna volani funkci s odvozovanym navratovym typem, vcetne vyrazu,
// promennych a navratovych hodnot."

#include "ast.h"
#include "semantic.h"

#include <stdio.h>

static AstNode *make_call(const char *name)
{
    return ast_call(name, 1);
}

static AstNode *make_first_body(int mode)
{
    if (mode == 0)
    {
        return make_call("later");
    }
    if (mode == 1)
    {
        return ast_binary(PREC_PLUS, make_call("later"), ast_int_lit(1, 1), 1);
    }
    if (mode == 2 || mode == 11)
    {
        AstNode *block = ast_block(1);
        ast_list_push(&block->block.stmts, ast_var_def("x", false, NULL, make_call("later"), 1));

        if (mode == 2)
        {
            ast_list_push(&block->block.stmts, ast_id("x", 1));
        }
        else
        {
            ast_list_push(&block->block.stmts, ast_binary(PREC_PLUS, ast_id("x", 1), ast_int_lit(1, 1), 1));
        }

        return block;
    }
    if (mode == 3)
    {
        AstNode *block = ast_block(1);
        ast_list_push(&block->block.stmts, ast_return(make_call("later"), 1));
        return block;
    }
    if (mode == 4)
    {
        return ast_binary(PREC_LESS, make_call("later"), ast_int_lit(10, 1), 1);
    }
    if (mode == 5)
    {
        AstNode *block = ast_block(1);
        ast_list_push(&block->block.stmts, ast_var_def("x", false, ast_type(TYPE_INT, 1), make_call("later"), 1));
        ast_list_push(&block->block.stmts, ast_id("x", 1));
        return block;
    }
    if (mode == 6)
    {
        AstNode *block = ast_block(1);
        ast_list_push(&block->block.stmts, ast_binary(PREC_PLUS, make_call("later"), ast_string_lit("x", 1), 1));
        ast_list_push(&block->block.stmts, ast_unit_lit(1));
        return block;
    }
    if (mode == 7)
    {
        return ast_binary(PREC_PLUS, make_call("later"), ast_string_lit("x", 1), 1);
    }
    if (mode == 8)
    {
        return make_call("middle");
    }
    if (mode == 9)
    {
        AstNode *block = ast_block(1);
        AstNode *thenBlock = ast_block(1);
        AstNode *elseBlock = ast_block(1);

        ast_list_push(&thenBlock->block.stmts, ast_unit_lit(1));
        ast_list_push(&elseBlock->block.stmts, ast_unit_lit(1));
        ast_list_push(&block->block.stmts, ast_if(make_call("later"), thenBlock, elseBlock, 1));

        return block;
    }
    if (mode == 10)
    {
        AstNode *call = make_call("later");
        ast_list_push(&call->call.args, ast_int_lit(1, 1));
        return call;
    }

    return ast_unit_lit(1);
}

static AstNode *make_later_body(int mode)
{
    if (mode == 0)
    {
        return ast_int_lit(7, 1);
    }
    if (mode == 1)
    {
        return ast_double_lit(2.5, 1);
    }
    if (mode == 2)
    {
        return ast_string_lit("s", 1);
    }
    if (mode == 3)
    {
        return ast_bool_lit(true, 1);
    }
    if (mode == 4)
    {
        AstNode *block = ast_block(1);
        ast_list_push(&block->block.stmts, ast_int_lit(9, 1));
        return block;
    }
    if (mode == 5)
    {
        return make_call("last");
    }

    return ast_unit_lit(1);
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
}

static int run_case(const char *name, int firstMode, int laterMode, DataType firstReturn, int expectedCode,
                    DataType expectedType)
{
    AstNode *program = ast_program(1);
    AstNode *first = ast_fn_def("first", false, 1);
    AstNode *later = ast_fn_def("later", false, 1);
    AstNode *middle = ast_fn_def("middle", false, 1);
    AstNode *last = ast_fn_def("last", false, 1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);

    if (firstReturn != TYPE_NONE)
    {
        first->fnDef.retType = ast_type(firstReturn, 1);
    }

    first->fnDef.body = make_first_body(firstMode);
    later->fnDef.body = make_later_body(laterMode);
    middle->fnDef.body = make_call("later");
    last->fnDef.body = ast_int_lit(11, 1);
    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_unit_lit(1);

    ast_list_push(&program->program.fns, first);
    ast_list_push(&program->program.fns, middle);
    ast_list_push(&program->program.fns, later);
    ast_list_push(&program->program.fns, last);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = 0;

    if (result != expectedCode)
    {
        printf("FAIL %s: expected %d, got %d\n", name, expectedCode, result);
        failed = 1;
    }
    else if (result == 0)
    {
        SymtableMember *member = symtable_get_member(program->program.globalSymtable, "first");

        if (member == NULL || member->func.returnType != expectedType)
        {
            printf("FAIL %s: expected type %d\n", name, expectedType);
            failed = 1;
        }
    }

    if (!failed)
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
    }

    ast_free_all();
    return failed;
}

int main(void)
{
    int failed = 0;

    failed += run_case("direct forward int", 0, 0, TYPE_NONE, 0, TYPE_INT);
    failed += run_case("forward arithmetic int", 1, 0, TYPE_NONE, 0, TYPE_INT);
    failed += run_case("forward arithmetic double", 1, 1, TYPE_NONE, 0, TYPE_DOUBLE);
    failed += run_case("forward value in local variable", 2, 0, TYPE_NONE, 0, TYPE_INT);
    failed += run_case("forward local variable arithmetic", 11, 0, TYPE_NONE, 0, TYPE_INT);
    failed += run_case("forward explicit int return", 3, 0, TYPE_INT, 0, TYPE_INT);
    failed += run_case("forward explicit double", 1, 0, TYPE_DOUBLE, 0, TYPE_DOUBLE);
    failed += run_case("forward comparison", 4, 0, TYPE_NONE, 0, TYPE_BOOLEAN);
    failed += run_case("forward inferred block", 0, 4, TYPE_NONE, 0, TYPE_INT);
    failed += run_case("forward three functions", 8, 0, TYPE_NONE, 0, TYPE_INT);
    failed += run_case("forward chain to last", 0, 5, TYPE_NONE, 0, TYPE_INT);
    failed += run_case("forward bool condition", 9, 3, TYPE_NONE, 0, TYPE_UNIT);
    failed += run_case("forward string concatenation", 7, 2, TYPE_NONE, 0, TYPE_STRING);
    failed += run_case("forward invalid mixed addition", 7, 0, TYPE_NONE, 6, TYPE_NONE);
    failed += run_case("forward wrong explicit return", 3, 2, TYPE_INT, 6, TYPE_NONE);
    failed += run_case("forward wrong local init", 5, 2, TYPE_NONE, 6, TYPE_NONE);
    failed += run_case("forward invalid standalone", 6, 0, TYPE_NONE, 6, TYPE_NONE);
    failed += run_case("forward wrong call arguments", 10, 0, TYPE_NONE, 5, TYPE_NONE);

    if (failed == 0)
    {
        printf("Semantic forward dependency tests passed\n");
        return 0;
    }

    printf("%d semantic forward dependency tests failed\n", failed);
    return 1;
}