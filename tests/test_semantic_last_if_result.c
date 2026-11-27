/**
 * @file test_semantic_last_if_result.c
 * @brief Tests for an if expression at the end of a function
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Otestuj navratove typy funkci, jejichz blok konci if jako vyraz, vcetne typove kompatibility a return ve
// vetvich."

#include "ast.h"
#include "semantic.h"
#include <stdio.h>

static AstNode *make_branch(int kind)
{
    if (kind == 0)
        return ast_int_lit(10, 1);
    if (kind == 1)
        return ast_double_lit(2.5, 1);
    if (kind == 2)
        return ast_string_lit("abc", 1);
    if (kind == 3)
        return ast_bool_lit(true, 1);
    if (kind == 4)
        return ast_unit_lit(1);
    if (kind == 5)
        return ast_return(ast_int_lit(10, 1), 1);
    if (kind == 6)
        return ast_return(ast_string_lit("bad", 1), 1);
    if (kind == 7)
        return ast_return(NULL, 1);
    return NULL;
}

static int run_case(const char *name, bool inferred, DataType explicitType, int thenKind, int elseKind,
                    int expectedError, DataType expectedType)
{
    AstNode *program = ast_program(1);
    AstNode *function = ast_fn_def("foo", false, 1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);
    AstNode *body = ast_block(1);

    if (!inferred)
        function->fnDef.retType = ast_type(explicitType, 1);
    function->fnDef.body = body;

    ast_list_push(&body->block.stmts, ast_if(ast_bool_lit(true, 1), make_branch(thenKind), make_branch(elseKind), 1));

    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_unit_lit(1);

    ast_list_push(&program->program.fns, function);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != expectedError;

    if (!failed && result == 0)
    {
        SymtableMember *member = symtable_get_member(program->program.globalSymtable, "foo");
        failed = member == NULL || member->func.returnType != expectedType;
    }

    if (failed)
        printf("FAIL %s: got %d, expected %d\n", name, result, expectedError);
    else
        printf("PASS %s\n", name);

    if (body->block.localSymtable != NULL)
    {
        symtable_free(body->block.localSymtable);
        body->block.localSymtable = NULL;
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

    failed += run_case("inferred Int", true, TYPE_NONE, 0, 0, 0, TYPE_INT);
    failed += run_case("inferred Double", true, TYPE_NONE, 0, 1, 0, TYPE_DOUBLE);
    failed += run_case("inferred String", true, TYPE_NONE, 2, 2, 0, TYPE_STRING);
    failed += run_case("inferred Boolean", true, TYPE_NONE, 3, 3, 0, TYPE_BOOLEAN);
    failed += run_case("inferred Unit", true, TYPE_NONE, 4, 4, 0, TYPE_UNIT);
    failed += run_case("explicit Int", false, TYPE_INT, 0, 0, 0, TYPE_INT);
    failed += run_case("explicit Double conversion", false, TYPE_DOUBLE, 0, 1, 0, TYPE_DOUBLE);
    failed += run_case("explicit Int mismatch", false, TYPE_INT, 0, 1, 6, TYPE_NONE);
    failed += run_case("explicit Double mismatch", false, TYPE_DOUBLE, 2, 2, 6, TYPE_NONE);
    failed += run_case("different branches", true, TYPE_NONE, 0, 2, 6, TYPE_NONE);
    failed += run_case("missing else Int", false, TYPE_INT, 0, -1, 6, TYPE_NONE);
    failed += run_case("missing else inferred", true, TYPE_NONE, 0, -1, 6, TYPE_NONE);
    failed += run_case("missing else Unit", true, TYPE_NONE, 4, -1, 0, TYPE_UNIT);
    failed += run_case("both return", false, TYPE_INT, 5, 5, 0, TYPE_INT);
    failed += run_case("return then expression", false, TYPE_INT, 5, 0, 6, TYPE_NONE);
    failed += run_case("expression then return", false, TYPE_INT, 0, 5, 6, TYPE_NONE);
    failed += run_case("wrong return type", false, TYPE_INT, 6, 5, 6, TYPE_NONE);
    failed += run_case("bare return for Int", false, TYPE_INT, 7, 5, 6, TYPE_NONE);
    failed += run_case("inferred with return", true, TYPE_NONE, 5, 5, 6, TYPE_NONE);
    failed += run_case("Unit ignores return value", false, TYPE_UNIT, 6, 0, 0, TYPE_UNIT);

    if (failed == 0)
    {
        printf("Semantic last if result tests passed\n");
        return 0;
    }

    printf("%d tests failed\n", failed);
    return 1;
}