/**
 * @file test_semantic_builtins.c
 * @brief Tests for semantic built-in functions
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

// AI-assisted code
// Prompt: "vytvor test pro prvni cast semantiky, ktery overi globalni tabulku a vestavene funkce"

#include "ast.h"
#include "semantic.h"

#include <stdio.h>

static int check_builtin(Symtable *table, char *name, DataType returnType, DataType *paramTypes, int numOfParams)
{
    SymtableMember *member = symtable_get_member(table, name);

    if (member == NULL)
    {
        printf("FAIL: %s not found\n", name);
        return 1;
    }

    if (member->dataType != TYPE_FUNC || member->func.returnType != returnType ||
        member->func.numOfParams != numOfParams || !member->func.isDefined || !member->func.isBuiltIn)
    {
        printf("FAIL: %s has wrong function data\n", name);
        return 1;
    }

    for (int i = 0; i < numOfParams; i++)
    {
        if (member->func.paramTypes == NULL || member->func.paramTypes[i] != paramTypes[i])
        {
            printf("FAIL: %s has wrong parameter type\n", name);
            return 1;
        }
    }

    return 0;
}

int main(void)
{
    int failed = 0;

    DataType anyParam[] = {TYPE_ANY};
    DataType doubleParam[] = {TYPE_DOUBLE};
    DataType stringParam[] = {TYPE_STRING};
    DataType stringIntIntParams[] = {TYPE_STRING, TYPE_INT, TYPE_INT};
    DataType stringIntParams[] = {TYPE_STRING, TYPE_INT};
    DataType intParam[] = {TYPE_INT};

    AstNode *program = ast_program(1);
    AstNode *mainFunction = ast_fn_def("main", true, 1);
    mainFunction->fnDef.retType = ast_type(TYPE_UNIT, 1);
    mainFunction->fnDef.body = ast_unit_lit(1);

    ast_list_push(&program->program.fns, mainFunction);

    int result = semantic_analyze(program);

    if (result != 0)
    {
        printf("FAIL: semantic_analyze returned %d\n", result);
        ast_free_all();
        return 1;
    }

    Symtable *table = program->program.globalSymtable;

    failed += check_builtin(table, "print", TYPE_UNIT, anyParam, 1);
    failed += check_builtin(table, "readLine", TYPE_STRING, NULL, 0);
    failed += check_builtin(table, "readInt", TYPE_INT, NULL, 0);
    failed += check_builtin(table, "readDouble", TYPE_DOUBLE, NULL, 0);
    failed += check_builtin(table, "toStr", TYPE_STRING, anyParam, 1);
    failed += check_builtin(table, "toInt", TYPE_INT, doubleParam, 1);
    failed += check_builtin(table, "strLength", TYPE_INT, stringParam, 1);
    failed += check_builtin(table, "subStr", TYPE_STRING, stringIntIntParams, 3);
    failed += check_builtin(table, "ord", TYPE_INT, stringIntParams, 2);
    failed += check_builtin(table, "chr", TYPE_STRING, intParam, 1);
    failed += check_builtin(table, "readBoolean", TYPE_BOOLEAN, NULL, 0);

    if (symtable_get_member(table, "doesNotExist") != NULL)
    {
        printf("FAIL: unknown function found\n");
        failed++;
    }

    symtable_free(table);
    program->program.globalSymtable = NULL;
    ast_free_all();

    if (failed == 0)
    {
        printf("Semantic built-in tests passed\n");
        return 0;
    }

    printf("%d semantic built-in tests failed\n", failed);
    return 1;
}