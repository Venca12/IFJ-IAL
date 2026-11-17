/**
 * @file codegen.c
 * @brief Code generator part of IFJ26 compiler
 * Project: Compiler IFJ26
 *
 * @author Bartolomej Pechacek <240191>
 */

#include "codegen.h"
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define INTERNAL_ERR 99
/* Function call / def:
 * Params are passed on stack, pushed left to right
 * 1. LABEL - name of func from global symtable / AST
 * 2. CREATEFRAME - create temporary frame for local variables
 * 3. PUSHFRAME - local frame
 * 4. DEFVAR LF@name - define variables on local frame (parameters)
 * 5. POPS LF@name - get their values from stack (right to left)
 * 6. generate code for statements
 * 7. PUSHS - save return value to stack
 * 8. POPFRAME - clean local frame
 */

void gen_function_header(const AstNode* func)
{
    if (func->kind != AST_FN_DEF)
    {
        fprintf(stderr, "ERROR: gen_function_header(): called on non-function node\n");
        exit(INTERNAL_ERR);
    }
    printf("LABEL %s\n", func->fnDef.name);
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    // Params could also be expressions, but here they will already be evaluated
    // Going backwards from last param (leftmost param pushed first)
    for (size_t i = func->fnDef.params.count; i > 0 ; i--)
    {
        if (func->fnDef.params.items == NULL || func->fnDef.params.items[i-1] == NULL)
        {
            fprintf(stderr, "ERROR: gen_function_header(): NULL parameter at index %ld\n", i-1);
            exit(INTERNAL_ERR);
        }
        const AstNode *param = func->fnDef.params.items[i-1];
        printf("DEFVAR LF@%s\n", param->param.name);
        printf("POPS LF@%s\n", param->param.name);
    }
}

void gen_function_call(const AstNode* call)
{
    if (call->kind != AST_CALL)
    {
        fprintf(stderr, "ERROR: gen_function_call(): called on non-call node\n");
        exit(INTERNAL_ERR);
    }
    // (Evaluate and) Push parameter to stack
    for (size_t i = 0; i < call->call.args.count; i++)
    {
        if (call->call.args.items == NULL || call->call.args.items[i] == NULL)
        {
            fprintf(stderr, "ERROR: gen_function_call(): NULL argument at index %ld\n", i-1);
            exit(INTERNAL_ERR);
        }
        switch (call->call.args.items[i]->kind)
        {
        case AST_CALL:
            gen_function_call(call->call.args.items[i]);
            break;
        case AST_ID:
            // Variable name in parameter
            // This means variable was already defined, with some value
            // Push variable into stack, by name - which is name mangled
            // So i need to know current level of indent
            break;
        case AST_EXPR_RAW:
            gen_eval_expr(call->call.args.items[i]);
            break;
        case AST_BOOL_LIT:
            printf("PUSHS bool@%s\n", call->call.args.items[i]->boolLit.value ? "true" : "false");
            break;
        case AST_INT_LIT:
            printf("PUSHS int@%lld\n", call->call.args.items[i]->intLit.value);
            break;
        case AST_DOUBLE_LIT:
            printf("PUSHS double@%a\n", call->call.args.items[i]->doubleLit.value);
            break;
        case AST_STRING_LIT:
            printf("PUSHS string@%s\n", gen_string_lit(call->call.args.items[i]->stringLit.value));
            break;
        default:
            break;
        }
    }

    printf("CALL %s\n", call->call.name);
} // end gen_function_call

// NEEDS TO BE CHANGED AFTER PRECEDENCE ANALYSIS IS FINISHED
void gen_eval_expr(const AstNode* expr)
{
    if (expr->kind != AST_EXPR_RAW)
    {
        fprintf(stderr, "ERROR: gen_eval_expr(): called on non-expr node\n");
        exit(INTERNAL_ERR);
    }
}

char* gen_string_lit(const char* lit)
{
    const size_t len = strlen(lit);
    if (len == 0)
    {
        return NULL;
    }
#define SAFETY_FACTOR 2
    char* result = malloc(len * SAFETY_FACTOR + 1);
    if (!result)
    {
        fprintf(stderr, "ERROR: gen_string_lit(): malloc() failed\n");
        exit(INTERNAL_ERR);
    }
    size_t newPos = 0;
    size_t newCap = len * SAFETY_FACTOR;
    for (size_t origPos = 0; origPos < len; origPos++)
    {
        // For each char in original literal, at most 5 characters (4+ending) get written.
        // newCap is equal to how many actual chars can be written into result (not counting ending char)
        // Thus newCap - 4 is the actual limit, when to reallocate
        if (newPos > newCap - 4)
        {
            char* tmpResult = realloc(result, newCap * SAFETY_FACTOR + 1);
            if (!tmpResult)
            {
                free(result);
                fprintf(stderr, "ERROR: gen_string_lit(): realloc() failed\n");
                exit(INTERNAL_ERR);
            }
            result = tmpResult;
            newCap = newCap * SAFETY_FACTOR;
        }

        if (lit[origPos] <= 32 || lit[origPos] == 35 || lit[origPos] == 92)
        {
            snprintf(result + newPos, 5, "\\%03d", (unsigned)lit[origPos]); // 5 = 4 characters + ending
            newPos += 4; // 4 characters written
        }
        else
        {
            result[newPos] = lit[origPos];
            newPos++;
        }
    }
#undef SAFETY_FACTOR
    return result;
}