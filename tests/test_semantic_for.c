/**
 * @file test_semantic_for.c
 * @brief Tests for semantic checking of for loops
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vygeneruj testy pro kontrolu for cyklu, mezi, kroku, strazi, scope a nemennosti ridici promenne v semanticke
// analyze IFJ26."

#include "ast.h"
#include "semantic.h"

#include <stdio.h>

static AstNode *make_value(int kind)
{
    if (kind == 1)
    {
        return ast_double_lit(1.5, 1);
    }
    if (kind == 2)
    {
        return ast_string_lit("bad", 1);
    }
    if (kind == 3)
    {
        return ast_id("i", 1);
    }
    if (kind == 4)
    {
        return ast_id("n", 1);
    }
    if (kind == 5)
    {
        return ast_call("later", 1);
    }
    if (kind == 6)
    {
        return ast_int_lit(0, 1);
    }
    if (kind == 7)
    {
        return ast_binary(PREC_PLUS, ast_int_lit(1, 1), ast_int_lit(2, 1), 1);
    }
    if (kind == 8)
    {
        return ast_binary(PREC_MINUS, ast_int_lit(0, 1), ast_int_lit(1, 1), 1);
    }

    return ast_int_lit(2, 1);
}

static AstNode *make_body(int kind)
{
    if (kind == 4)
    {
        return ast_id("i", 1);
    }

    AstNode *body = ast_block(1);

    if (kind == 1)
    {
        ast_list_push(&body->block.stmts, ast_assign("i", ast_int_lit(4, 1), 1));
    }
    else if (kind == 2)
    {
        ast_list_push(&body->block.stmts, ast_var_def("i", false, NULL, ast_int_lit(4, 1), 1));
    }
    else if (kind == 3)
    {
        ast_list_push(&body->block.stmts, ast_id("missing", 1));
    }
    else if (kind == 5)
    {
        ast_list_push(&body->block.stmts, ast_unit_lit(1));
    }
    else if (kind == 6)
    {
        ast_list_push(&body->block.stmts, ast_var_def("x", false, NULL, ast_id("i", 1), 1));
    }
    else if (kind == 7)
    {
        AstNode *nested = ast_for("j", 1);
        nested->forStmt.from = ast_int_lit(1, 1);
        nested->forStmt.to = ast_id("i", 1);
        nested->forStmt.body = ast_block(1);

        ast_list_push(&nested->forStmt.body->block.stmts, ast_id("j", 1));
        ast_list_push(&body->block.stmts, nested);
    }
    else if (kind == 8)
    {
        AstNode *call = ast_call("chr", 1);

        ast_list_push(&call->call.args, ast_string_lit("bad", 1));
        ast_list_push(&body->block.stmts, call);
    }
    else
    {
        ast_list_push(&body->block.stmts, ast_id("i", 1));
    }

    return body;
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
    else if (node->kind == AST_FOR)
    {
        free_tables(node->forStmt.body);
    }
    else if (node->kind == AST_IF)
    {
        free_tables(node->ifStmt.thenBranch);
        free_tables(node->ifStmt.elseBranch);
    }
}

static int run_case(const char *name, int from, int to, int step, int guard, int body, int post, int expected)
{
    AstNode *program = ast_program(1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);

    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_block(1);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("n", false, NULL, ast_int_lit(5, 1), 1));

    AstNode *loop = ast_for("i", 1);

    loop->forStmt.from = make_value(from);
    loop->forStmt.to = make_value(to);

    if (step >= 0)
    {
        loop->forStmt.step = make_value(step);
    }

    loop->forStmt.body = make_body(body);

    if (guard == 0)
    {
        ast_list_push(&loop->forStmt.guards, ast_binary(PREC_LESS, ast_id("i", 1), ast_int_lit(5, 1), 1));
    }
    if (guard == 1)
    {
        ast_list_push(&loop->forStmt.guards, ast_int_lit(5, 1));
    }
    if (guard == 2)
    {
        ast_list_push(&loop->forStmt.guards, ast_id("missing", 1));
    }
    if (guard == 3)
    {
        ast_list_push(&loop->forStmt.guards, ast_binary(PREC_GREATER, ast_id("i", 1), ast_int_lit(0, 1), 1));
        ast_list_push(&loop->forStmt.guards, ast_bool_lit(true, 1));
    }

    ast_list_push(&mainFunction->fnDef.body->block.stmts, loop);

    if (post == 1)
    {
        ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_id("i", 1));
    }

    ast_list_push(&program->program.fns, mainFunction);

    AstNode *later = ast_fn_def("later", false, 1);
    later->fnDef.body = ast_int_lit(2, 1);

    ast_list_push(&program->program.fns, later);

    int result = semantic_analyze(program);
    int failed = result != expected;

    if (failed)
    {
        printf("FAIL %s: expected %d, got %d\n", name, expected, result);
    }
    else if (result == 0 && loop->forStmt.body->kind == AST_BLOCK)
    {
        Symtable *table = loop->forStmt.body->block.localSymtable;
        SymtableMember *member = NULL;

        if (table != NULL)
        {
            member = symtable_get_member(table, "i");
        }

        if (member == NULL || member->dataType != TYPE_INT || member->var.isModifiable)
        {
            printf("FAIL %s: missing immutable Int control variable\n", name);
            failed = 1;
        }
    }

    if (!failed)
    {
        printf("PASS %s\n", name);
    }

    free_tables(mainFunction->fnDef.body);

    if (program->program.globalSymtable != NULL)
    {
        symtable_free(program->program.globalSymtable);
    }

    ast_free_all();

    return failed;
}

static int run_inferred(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = ast_fn_def("foo", false, 1);

    foo->fnDef.body = ast_block(1);

    AstNode *loop = ast_for("i", 1);

    loop->forStmt.from = ast_int_lit(0, 1);
    loop->forStmt.to = ast_int_lit(10, 1);
    loop->forStmt.body = make_body(5);

    ast_list_push(&foo->fnDef.body->block.stmts, loop);
    ast_list_push(&program->program.fns, foo);

    AstNode *mainFunction = ast_fn_def("main", true, 1);

    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_unit_lit(1);

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *member = symtable_get_member(program->program.globalSymtable, "foo");

    int failed = result != 0 || member == NULL || member->func.returnType != TYPE_UNIT;

    if (failed)
    {
        printf("FAIL inferred Unit after for\n");
    }
    else
    {
        printf("PASS inferred Unit after for\n");
    }

    free_tables(foo->fnDef.body);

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

    failed += run_case("simple for", 0, 0, -1, -1, 0, 0, 0);
    failed += run_case("for with Int step", 0, 0, 0, -1, 0, 0, 0);
    failed += run_case("for with negative step", 0, 0, 8, -1, 0, 0, 0);
    failed += run_case("for with Int expression step", 0, 0, 7, -1, 0, 0, 0);
    failed += run_case("for from outer variable", 4, 4, -1, -1, 0, 0, 0);
    failed += run_case("for unknown lower", 3, 0, -1, -1, 0, 0, 3);
    failed += run_case("for bad lower type", 2, 0, -1, -1, 0, 0, 6);
    failed += run_case("for bad upper type", 0, 1, -1, -1, 0, 0, 6);
    failed += run_case("for bad step type", 0, 0, 2, -1, 0, 0, 6);
    failed += run_case("for step literal zero", 0, 0, 6, -1, 0, 0, 10);
    failed += run_case("for valid guard", 0, 0, -1, 0, 0, 0, 0);
    failed += run_case("for multiple guards", 0, 0, -1, 3, 0, 0, 0);
    failed += run_case("for bad guard type", 0, 0, -1, 1, 0, 0, 6);
    failed += run_case("for unknown guard identifier", 0, 0, -1, 2, 0, 0, 3);
    failed += run_case("for immutable control", 0, 0, -1, -1, 1, 0, 7);
    failed += run_case("for duplicate control in body", 0, 0, -1, -1, 2, 0, 4);
    failed += run_case("for unknown body identifier", 0, 0, -1, -1, 3, 0, 3);
    failed += run_case("for one line body", 0, 0, -1, -1, 4, 0, 0);
    failed += run_case("for body variable inferred", 0, 0, -1, -1, 6, 0, 0);
    failed += run_case("for nested loop", 0, 0, -1, -1, 7, 0, 0);
    failed += run_case("for wrong call argument", 0, 0, -1, -1, 8, 0, 5);
    failed += run_case("for out of scope control", 0, 0, -1, -1, 0, 1, 3);
    failed += run_case("for forward inferred lower", 5, 0, -1, -1, 0, 0, 0);
    failed += run_case("for forward inferred upper", 0, 5, -1, -1, 0, 0, 0);
    failed += run_case("for forward inferred step", 0, 0, 5, -1, 0, 0, 0);
    failed += run_inferred();

    if (failed == 0)
    {
        printf("Semantic for tests passed\n");
        return 0;
    }

    printf("%d semantic for tests failed\n", failed);
    return 1;
}