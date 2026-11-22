/**
 * @file test_semantic_returns.c
 * @brief Tests for semantic return checking
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "vytvor testy pro return a kontrolu navratoveho typu funkce"

#include "ast.h"
#include "semantic.h"

#include <stdio.h>

static AstNode *create_function(char *name, bool isMain, DataType returnType)
{
    AstNode *function = ast_fn_def(name, isMain, 1);
    function->fnDef.retType = ast_type(returnType, 1);
    function->fnDef.body = ast_block(1);

    return function;
}

static void cleanup_program(AstNode *program)
{
    for (size_t i = 0; i < program->program.fns.count; i++)
    {
        AstNode *function = program->program.fns.items[i];

        if (function->fnDef.body != NULL && function->fnDef.body->kind == AST_BLOCK && function->fnDef.body->block.localSymtable != NULL)
        {
            symtable_free(function->fnDef.body->block.localSymtable);
            function->fnDef.body->block.localSymtable = NULL;
        }
    }

    if (program->program.globalSymtable != NULL)
    {
        symtable_free(program->program.globalSymtable);
        program->program.globalSymtable = NULL;
    }

    ast_free_all();
}

static int test_correct_int_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_return(ast_int_lit(10, 1), 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_wrong_int_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_return(ast_double_lit(2.5, 1), 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_int_to_double_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_DOUBLE);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_return(ast_int_lit(10, 1), 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_bare_unit_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_UNIT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_return(NULL, 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_bare_non_unit_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_return(NULL, 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_value_return_from_unit(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_UNIT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_return(ast_string_lit("hello", 1), 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_return_without_explicit_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.body = ast_block(1);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_return(ast_int_lit(10, 1), 1));

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_implicit_int_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_int_lit(10, 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_wrong_implicit_return_type(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_string_lit("hello", 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_implicit_int_to_double_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_DOUBLE);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_int_lit(10, 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

// AI-assisted code
// Prompt: "Pridej testy pro implicitni navrat posledniho vyrazu funkce."

static int test_variable_as_implicit_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));
    ast_list_push(&foo->fnDef.body->block.stmts, ast_id("x", 2));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_definition_at_end_returns_unit(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_expression_as_implicit_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_DOUBLE);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    AstNode *expression = ast_binary(PREC_PLUS, ast_int_lit(10, 1), ast_double_lit(2.5, 1), 1);

    ast_list_push(&foo->fnDef.body->block.stmts, expression);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

// AI-assisted code
// Prompt: "Pridej testy pro odvozeni navratoveho typu funkce bez anotace."

static int test_inferred_int_return_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.body = ast_block(1);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_int_lit(10, 1));

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *member = symtable_get_member(program->program.globalSymtable, "foo");

    int failed = result != 0 || member == NULL || member->func.returnType != TYPE_INT;

    cleanup_program(program);

    return failed;
}

static int test_inferred_double_return_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.body = ast_block(1);

    AstNode *expression = ast_binary(PREC_PLUS, ast_int_lit(10, 1), ast_double_lit(2.5, 1), 1);

    ast_list_push(&foo->fnDef.body->block.stmts, expression);

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *member = symtable_get_member(program->program.globalSymtable, "foo");

    int failed = result != 0 || member == NULL || member->func.returnType != TYPE_DOUBLE;

    cleanup_program(program);

    return failed;
}

static int test_inferred_variable_return_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.body = ast_block(1);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_var_def("x", false, ast_type(TYPE_STRING, 1), ast_string_lit("hello", 1), 1));
    ast_list_push(&foo->fnDef.body->block.stmts, ast_id("x", 2));

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *member = symtable_get_member(program->program.globalSymtable, "foo");

    int failed = result != 0 || member == NULL || member->func.returnType != TYPE_STRING;

    cleanup_program(program);

    return failed;
}

static int test_inferred_unit_return_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.body = ast_block(1);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_var_def("x", false, ast_type(TYPE_INT, 1), ast_int_lit(10, 1), 1));

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *member = symtable_get_member(program->program.globalSymtable, "foo");

    int failed = result != 0 || member == NULL || member->func.returnType != TYPE_UNIT;

    cleanup_program(program);

    return failed;
}

static int test_call_inferred_function(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.body = ast_block(1);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_int_lit(10, 1));

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    AstNode *call = ast_call("foo", 2);

    ast_list_push(&mainFunction->fnDef.body->block.stmts, ast_var_def("x", false, ast_type(TYPE_INT, 2), call, 2));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

// AI-assisted code
// Prompt: "Pridej testy pro odvozeni navratoveho typu pres dopredne volani funkce."

static int test_forward_inferred_return_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.body = ast_block(1);

    AstNode *fooCall = ast_call("bar", 1);
    ast_list_push(&foo->fnDef.body->block.stmts, fooCall);

    AstNode *bar = ast_fn_def("bar", false, 1);
    bar->fnDef.body = ast_block(1);

    ast_list_push(&bar->fnDef.body->block.stmts, ast_int_lit(10, 1));

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, bar);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *fooMember = symtable_get_member(program->program.globalSymtable, "foo");
    SymtableMember *barMember = symtable_get_member(program->program.globalSymtable, "bar");

    int failed = result != 0 ||
                 fooMember == NULL ||
                 barMember == NULL ||
                 fooMember->func.returnType != TYPE_INT ||
                 barMember->func.returnType != TYPE_INT;

    cleanup_program(program);

    return failed;
}

static int test_forward_inferred_return_chain(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.body = ast_block(1);
    ast_list_push(&foo->fnDef.body->block.stmts, ast_call("bar", 1));

    AstNode *bar = ast_fn_def("bar", false, 1);
    bar->fnDef.body = ast_block(1);
    ast_list_push(&bar->fnDef.body->block.stmts, ast_call("baz", 1));

    AstNode *baz = ast_fn_def("baz", false, 1);
    baz->fnDef.body = ast_block(1);
    ast_list_push(&baz->fnDef.body->block.stmts, ast_string_lit("hello", 1));

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, bar);
    ast_list_push(&program->program.fns, baz);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    SymtableMember *fooMember = symtable_get_member(program->program.globalSymtable, "foo");
    SymtableMember *barMember = symtable_get_member(program->program.globalSymtable, "bar");
    SymtableMember *bazMember = symtable_get_member(program->program.globalSymtable, "baz");

    int failed = result != 0 ||
                 fooMember == NULL ||
                 barMember == NULL ||
                 bazMember == NULL ||
                 fooMember->func.returnType != TYPE_STRING ||
                 barMember->func.returnType != TYPE_STRING ||
                 bazMember->func.returnType != TYPE_STRING;

    cleanup_program(program);

    return failed;
}

// AI-assisted code
// Prompt: "Pridej testy pro primou a neprimou rekurzi bez explicitniho navratoveho typu."

static int test_direct_recursion_without_return_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.body = ast_block(1);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_call("foo", 1));

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_indirect_recursion_without_return_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.body = ast_block(1);
    ast_list_push(&foo->fnDef.body->block.stmts, ast_call("bar", 1));

    AstNode *bar = ast_fn_def("bar", false, 1);
    bar->fnDef.body = ast_block(1);
    ast_list_push(&bar->fnDef.body->block.stmts, ast_call("foo", 1));

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, bar);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_recursive_function_with_return_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = create_function("foo", false, TYPE_INT);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_call("foo", 1));

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

// AI-assisted code
// Prompt: "Pridej testy pro return ve vsech vetvich if na konci funkce."

static int test_if_all_branches_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    AstNode *thenBlock = ast_block(1);
    AstNode *elseBlock = ast_block(1);

    ast_list_push(&thenBlock->block.stmts, ast_return(ast_int_lit(10, 1), 1));
    ast_list_push(&elseBlock->block.stmts, ast_return(ast_int_lit(20, 1), 1));

    AstNode *condition = ast_binary(PREC_LESS, ast_int_lit(1, 1), ast_int_lit(2, 1), 1);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_if(condition, thenBlock, elseBlock, 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_if_missing_else_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    AstNode *thenBlock = ast_block(1);

    ast_list_push(&thenBlock->block.stmts, ast_return(ast_int_lit(10, 1), 1));

    AstNode *condition = ast_binary(PREC_LESS, ast_int_lit(1, 1), ast_int_lit(2, 1), 1);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_if(condition, thenBlock, NULL, 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_if_one_branch_without_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    AstNode *thenBlock = ast_block(1);
    AstNode *elseBlock = ast_block(1);

    ast_list_push(&thenBlock->block.stmts, ast_return(ast_int_lit(10, 1), 1));
    ast_list_push(&elseBlock->block.stmts, ast_int_lit(20, 1));

    AstNode *condition = ast_binary(PREC_LESS, ast_int_lit(1, 1), ast_int_lit(2, 1), 1);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_if(condition, thenBlock, elseBlock, 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_nested_if_all_branches_return(void)
{
    AstNode *program = ast_program(1);
    AstNode *foo = create_function("foo", false, TYPE_INT);
    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    AstNode *outerThen = ast_block(1);
    AstNode *outerElse = ast_block(1);

    ast_list_push(&outerThen->block.stmts, ast_return(ast_int_lit(10, 1), 1));

    AstNode *innerThen = ast_block(1);
    AstNode *innerElse = ast_block(1);

    ast_list_push(&innerThen->block.stmts, ast_return(ast_int_lit(20, 1), 1));
    ast_list_push(&innerElse->block.stmts, ast_return(ast_int_lit(30, 1), 1));

    AstNode *innerCondition = ast_binary(PREC_LESS, ast_int_lit(2, 1), ast_int_lit(3, 1), 1);
    AstNode *innerIf = ast_if(innerCondition, innerThen, innerElse, 1);

    ast_list_push(&outerElse->block.stmts, innerIf);

    AstNode *outerCondition = ast_binary(PREC_LESS, ast_int_lit(1, 1), ast_int_lit(2, 1), 1);

    ast_list_push(&foo->fnDef.body->block.stmts, ast_if(outerCondition, outerThen, outerElse, 1));

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

// AI-assisted code
// Prompt: "Pridej testy pro explicitni navratovy typ jednorradkove funkce."

static int test_one_line_correct_int_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.retType = ast_type(TYPE_INT, 1);
    foo->fnDef.body = ast_int_lit(10, 1);

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_one_line_wrong_return_type(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.retType = ast_type(TYPE_INT, 1);
    foo->fnDef.body = ast_string_lit("hello", 1);

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 6;

    cleanup_program(program);

    return failed;
}

static int test_one_line_int_to_double(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.retType = ast_type(TYPE_DOUBLE, 1);
    foo->fnDef.body = ast_int_lit(10, 1);

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

static int test_one_line_undefined_identifier(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.retType = ast_type(TYPE_INT, 1);
    foo->fnDef.body = ast_id("x", 1);

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 3;

    cleanup_program(program);

    return failed;
}

static int test_one_line_unit_ignores_value(void)
{
    AstNode *program = ast_program(1);

    AstNode *foo = ast_fn_def("foo", false, 1);
    foo->fnDef.retType = ast_type(TYPE_UNIT, 1);
    foo->fnDef.body = ast_string_lit("hello", 1);

    AstNode *mainFunction = create_function("main", true, TYPE_UNIT);

    ast_list_push(&program->program.fns, foo);
    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);
    int failed = result != 0;

    cleanup_program(program);

    return failed;
}

int main(void)
{
    int failed = 0;

    failed += test_correct_int_return();
    failed += test_wrong_int_return();
    failed += test_int_to_double_return();
    failed += test_bare_unit_return();
    failed += test_bare_non_unit_return();
    failed += test_value_return_from_unit();
    failed += test_return_without_explicit_type();
    failed += test_implicit_int_return();
    failed += test_wrong_implicit_return_type();
    failed += test_implicit_int_to_double_return();
    failed += test_variable_as_implicit_return();
    failed += test_definition_at_end_returns_unit();
    failed += test_expression_as_implicit_return();
    failed += test_inferred_int_return_type();
    failed += test_inferred_double_return_type();
    failed += test_inferred_variable_return_type();
    failed += test_inferred_unit_return_type();
    failed += test_call_inferred_function();
    failed += test_forward_inferred_return_type();
    failed += test_forward_inferred_return_chain();
    failed += test_direct_recursion_without_return_type();
    failed += test_indirect_recursion_without_return_type();
    failed += test_recursive_function_with_return_type();
    failed += test_if_all_branches_return();
    failed += test_if_missing_else_return();
    failed += test_if_one_branch_without_return();
    failed += test_nested_if_all_branches_return();
    failed += test_one_line_correct_int_type();
    failed += test_one_line_wrong_return_type();
    failed += test_one_line_int_to_double();
    failed += test_one_line_undefined_identifier();
    failed += test_one_line_unit_ignores_value();

    if (failed == 0)
    {
        printf("Semantic return tests passed\n");
        return 0;
    }

    printf("%d semantic return tests failed\n", failed);
    return 1;
}