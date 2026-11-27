/**
 * @file test_semantic_if_expression.c
 * @brief Tests for CONTROL if expressions and one-line branches
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "Vygeneruj testy pro if jako vyraz a jednoradkove vetve v rozsireni CONTROL, vcetne typu, scope a chyb."

#include "ast.h"
#include "semantic.h"

#include <stdio.h>

static AstNode *make_branch(int kind)
{
    if (kind == 0)
    {
        return ast_int_lit(7, 1);
    }
    if (kind == 1)
    {
        return ast_double_lit(2.5, 1);
    }
    if (kind == 2)
    {
        return ast_string_lit("abc", 1);
    }
    if (kind == 3)
    {
        return ast_bool_lit(true, 1);
    }
    if (kind == 4)
    {
        return ast_unit_lit(1);
    }
    if (kind == 5)
    {
        return ast_id("missing", 1);
    }
    if (kind == 6)
    {
        return ast_binary(PREC_PLUS, ast_int_lit(1, 1), ast_string_lit("bad", 1), 1);
    }
    if (kind == 7 || kind == 8)
    {
        AstNode *block = ast_block(1);
        ast_list_push(&block->block.stmts, ast_var_def("local", false, NULL, ast_int_lit(8, 1), 1));

        if (kind == 7)
        {
            ast_list_push(&block->block.stmts, ast_id("local", 1));
        }
        else
        {
            ast_list_push(&block->block.stmts, ast_var_def("local", false, NULL, ast_int_lit(9, 1), 1));
        }

        return block;
    }
    if (kind == 9)
    {
        return ast_call("readInt", 1);
    }
    if (kind == 10)
    {
        return ast_call("chr", 1);
    }
    if (kind == 11)
    {
        return ast_assign("x", ast_int_lit(2, 1), 1);
    }
    if (kind == 12)
    {
        return ast_assign("missing", ast_int_lit(2, 1), 1);
    }
    if (kind == 13)
    {
        AstNode *block = ast_block(1);
        ast_list_push(&block->block.stmts, ast_var_def("local", false, NULL, ast_int_lit(1, 1), 1));
        ast_list_push(&block->block.stmts, ast_unit_lit(1));
        return block;
    }

    return ast_unit_lit(1);
}

static AstNode *make_condition(int kind)
{
    if (kind == 1)
    {
        return ast_int_lit(1, 1);
    }
    if (kind == 2)
    {
        return ast_id("missing", 1);
    }
    if (kind == 3)
    {
        return ast_call("readBoolean", 1);
    }

    return ast_bool_lit(true, 1);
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
    else if (node->kind == AST_VAR_DEF)
    {
        free_tables(node->varDef.init);
    }
    else if (node->kind == AST_ASSIGN)
    {
        free_tables(node->assign.value);
    }
    else if (node->kind == AST_RETURN)
    {
        free_tables(node->ret.value);
    }
    else if (node->kind == AST_BINARY)
    {
        free_tables(node->binaryOp.lNode);
        free_tables(node->binaryOp.rNode);
    }
    else if (node->kind == AST_UNARY)
    {
        free_tables(node->unaryOp.expr);
    }
    else if (node->kind == AST_CALL)
    {
        for (size_t i = 0; i < node->call.args.count; i++)
        {
            free_tables(node->call.args.items[i]);
        }
    }
}

static int run_case(const char *name, int placement, int condition, int thenKind, int elseKind, int nested,
                    int expected, DataType expectedType)
{
    AstNode *program = ast_program(1);
    AstNode *function = ast_fn_def("foo", false, 1);
    AstNode *elseBranch = NULL;

    if (elseKind >= 0)
    {
        elseBranch = make_branch(elseKind);
    }

    if (nested)
    {
        elseBranch = ast_if(ast_bool_lit(true, 1), ast_int_lit(3, 1), elseBranch, 1);
    }

    AstNode *conditional = ast_if(make_condition(condition), make_branch(thenKind), elseBranch, 1);

    if (placement == 0)
    {
        function->fnDef.body = conditional;
    }
    else if (placement == 1 || placement == 2)
    {
        if (placement == 1)
        {
            function->fnDef.retType = ast_type(TYPE_DOUBLE, 1);
        }
        else
        {
            function->fnDef.retType = ast_type(TYPE_INT, 1);
        }

        function->fnDef.body = conditional;
    }
    else
    {
        AstNode *block = ast_block(1);

        if (placement == 3)
        {
            ast_list_push(&block->block.stmts, ast_var_def("result", false, NULL, conditional, 1));
            ast_list_push(&block->block.stmts, ast_id("result", 1));
        }
        else if (placement == 4)
        {
            ast_list_push(&block->block.stmts,
                          ast_var_def("result", true, ast_type(TYPE_INT, 1), ast_int_lit(0, 1), 1));
            ast_list_push(&block->block.stmts, ast_assign("result", conditional, 1));
            ast_list_push(&block->block.stmts, ast_id("result", 1));
        }
        else if (placement == 5)
        {
            function->fnDef.retType = ast_type(TYPE_INT, 1);
            ast_list_push(&block->block.stmts, ast_return(conditional, 1));
        }
        else if (placement == 6)
        {
            function->fnDef.retType = ast_type(TYPE_UNIT, 1);
            ast_list_push(&block->block.stmts, ast_var_def("x", true, NULL, ast_int_lit(0, 1), 1));
            ast_list_push(&block->block.stmts, conditional);
            ast_list_push(&block->block.stmts, ast_unit_lit(1));
        }
        else if (placement == 7)
        {
            ast_list_push(&block->block.stmts, ast_var_def("x", true, NULL, ast_int_lit(0, 1), 1));
            ast_list_push(&block->block.stmts, ast_var_def("result", false, NULL, conditional, 1));
            ast_list_push(&block->block.stmts, ast_id("result", 1));
        }
        else if (placement == 8)
        {
            function->fnDef.retType = ast_type(TYPE_UNIT, 1);
            AstNode *call = ast_call("print", 1);
            ast_list_push(&call->call.args, conditional);
            ast_list_push(&block->block.stmts, call);
        }

        function->fnDef.body = block;
    }

    AstNode *mainFunction = ast_fn_def("main", true, 1);
    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_unit_lit(1);

    ast_list_push(&program->program.fns, function);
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
        SymtableMember *member = symtable_get_member(program->program.globalSymtable, "foo");

        if (member == NULL || member->func.returnType != expectedType)
        {
            printf("FAIL %s: expected return type %d\n", name, expectedType);
            failed = 1;
        }
    }

    if (failed == 0)
    {
        printf("PASS %s\n", name);
    }

    free_tables(function->fnDef.body);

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

    failed += run_case("if int int", 0, 0, 0, 0, 0, 0, TYPE_INT);
    failed += run_case("if int double", 0, 0, 0, 1, 0, 0, TYPE_DOUBLE);
    failed += run_case("if double int", 0, 0, 1, 0, 0, 0, TYPE_DOUBLE);
    failed += run_case("if string string", 0, 0, 2, 2, 0, 0, TYPE_STRING);
    failed += run_case("if bool bool", 0, 0, 3, 3, 0, 0, TYPE_BOOLEAN);
    failed += run_case("if unit unit", 0, 0, 4, 4, 0, 0, TYPE_UNIT);
    failed += run_case("if int string", 0, 0, 0, 2, 0, 6, TYPE_NONE);
    failed += run_case("if missing else", 0, 0, 0, -1, 0, 6, TYPE_NONE);
    failed += run_case("if integer condition", 0, 1, 0, 0, 0, 6, TYPE_NONE);
    failed += run_case("if unknown condition", 0, 2, 0, 0, 0, 3, TYPE_NONE);
    failed += run_case("if builtin boolean condition", 0, 3, 0, 0, 0, 0, TYPE_INT);
    failed += run_case("if unknown branch identifier", 0, 0, 5, 0, 0, 3, TYPE_NONE);
    failed += run_case("if invalid branch expression", 0, 0, 6, 0, 0, 6, TYPE_NONE);
    failed += run_case("if nested else if", 0, 0, 0, 0, 1, 0, TYPE_INT);
    failed += run_case("if nested double", 0, 0, 0, 1, 1, 0, TYPE_DOUBLE);
    failed += run_case("if nested incompatible", 0, 0, 0, 2, 1, 6, TYPE_NONE);
    failed += run_case("if local variable in block", 0, 0, 7, 0, 0, 0, TYPE_INT);
    failed += run_case("if duplicate variable in block", 0, 0, 8, 0, 0, 4, TYPE_NONE);
    failed += run_case("if block ending unit", 0, 0, 13, 4, 0, 0, TYPE_UNIT);
    failed += run_case("if valid builtin call", 0, 0, 9, 0, 0, 0, TYPE_INT);
    failed += run_case("if invalid builtin call", 0, 0, 10, 0, 0, 5, TYPE_NONE);
    failed += run_case("if explicit double result", 1, 0, 0, 1, 0, 0, TYPE_DOUBLE);
    failed += run_case("if explicit int mismatch", 2, 0, 0, 1, 0, 6, TYPE_NONE);
    failed += run_case("if in variable initializer", 3, 0, 0, 0, 0, 0, TYPE_INT);
    failed += run_case("if initializer with local branch", 3, 0, 7, 0, 0, 0, TYPE_INT);
    failed += run_case("if in assignment", 4, 0, 0, 0, 0, 0, TYPE_INT);
    failed += run_case("if assignment type mismatch", 4, 0, 0, 1, 0, 6, TYPE_NONE);
    failed += run_case("if in explicit return", 5, 0, 0, 0, 0, 0, TYPE_INT);
    failed += run_case("if statement one line assignment", 6, 0, 11, 11, 0, 0, TYPE_UNIT);
    failed += run_case("if statement one line unknown", 6, 0, 5, 0, 0, 3, TYPE_NONE);
    failed += run_case("if statement one line invalid", 6, 0, 6, 0, 0, 6, TYPE_NONE);
    failed += run_case("if statement one line unknown assignment", 6, 0, 12, 11, 0, 7, TYPE_NONE);
    failed += run_case("if statement else if one line unknown", 6, 0, 11, 5, 1, 3, TYPE_NONE);
    failed += run_case("if expression one line assignment", 7, 0, 11, 11, 0, 0, TYPE_UNIT);
    failed += run_case("if used as function argument", 8, 0, 0, 1, 0, 0, TYPE_UNIT);
    failed += run_case("if bad function argument", 8, 0, 0, 2, 0, 6, TYPE_NONE);

    if (failed == 0)
    {
        printf("Semantic if expression tests passed\n");
        return 0;
    }

    printf("%d semantic if expression tests failed\n", failed);
    return 1;
}