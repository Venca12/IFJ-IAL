/**
 * @file codegen.c
 * @brief Code generator part of IFJ26 compiler
 * Project: Compiler IFJ26
 *
 * @author Bartolomej Pechacek <240191>
 */

#include "codegen.h"
#include "ast.h"
#include "symtable.h"
#include "linked_list.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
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

typedef enum BuiltInFuncs
{
    CHR,
    ORD,
    PRINT,
    TOSTR,
    TOINT,
    SUBSTR,
    READINT,
    READLINE,
    STRLENGTH,
    READDOUBLE
} BuiltInFuncs;

int gen_hash_builtin(const char* str)
{
    const size_t len = strlen(str);
    switch (len)
    {
    case 3: // ord or chr
        if (str[0] == 'c')
        {
            return CHR;
        }
        return ORD;
    case 5: // print, toStr, toInt
        if (str[0] == 'p')
        {
            return PRINT;
        }
        if (str[2] == 'S')
        {
            return TOSTR;
        }
        return TOINT;
    case 6: // subStr
    case 7: // readInt
    case 8: // readLine
    case 9: // strLength
    case 10: // readDouble
        return (int)len - 1;
    default:
        return -1;
    }
}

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

void gen_function_call(const AstNode* call, Symtable* table)
{
    if (call->kind != AST_CALL)
    {
        fprintf(stderr, "ERROR: gen_function_call(): called on non-call node\n");
        exit(INTERNAL_ERR);
    }

    // Get function entry from global symbol table
    const SymtableMember* tableEntry = symtable_get_member(table, call->call.name);
    if (tableEntry == NULL)
    {
        fprintf(stderr, "ERROR: gen_function_call(): table entry \"%s\" not found\n", call->call.name);
        exit(INTERNAL_ERR);
    }

    // (Evaluate and) Push parameters to stack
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
            // If a function returns value on stack, this should be fine
            // Function gets called, evaluated, its return value is left on stack, so original call can be made.
            gen_function_call(call->call.args.items[i], table);
            break;
        case AST_ID:
            // Variable name in parameter
            // This means variable was already defined, with some value
            // Push variable into stack, by name - which is name mangled
            // So i need to know current level of indent
            break;
        case AST_EXPR_RAW:
            // TODO: placeholder until precedence analysis makes expr tree
            gen_eval_expr(call->call.args.items[i]);
            break;
        // All literals can be just pushed to stack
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
            fprintf(stderr, "ERROR: gen_function_call(): unexpected node type passed as a parameter\n");
            exit(INTERNAL_ERR);
        }
    }
    if (!tableEntry->func.isBuiltIn)
    {
        // user defined functions just get called
        printf("CALL %s\n", call->call.name);
    }
    else
    {
        // code for prebuilt functions generates in place
        gen_builtin_funcs(call);
    }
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

void gen_builtin_funcs(const AstNode* call)
{
    switch (gen_hash_builtin(call->call.name))
    {
    case ORD:
        gen_ord(call);
        break;
    case CHR:
        gen_chr(call);
        break;
    case PRINT:
        gen_print(call);
        break;
    case TOSTR:
        gen_tostr(call);
        break;
    case TOINT:
        gen_toint(call);
        break;
    case SUBSTR:
        gen_substr(call);
        break;
    case READINT:
        gen_readint(call);
        break;
    case READLINE:
        gen_readline(call);
        break;
    case STRLENGTH:
        gen_strlength(call);
        break;
    case READDOUBLE:
        gen_readdouble(call);
        break;
    default:
        fprintf(stderr, "ERROR: gen_builtin_funcs(): unexpected node type passed as a parameter\n");
        exit(INTERNAL_ERR);
    }
}

void gen_ord(const AstNode* call, const LinkedList* list, size_t* continueCounter, const bool tempFrameActive)
{
    // Because of parameters being "parsed" before this gets called, their values are already on stack.
    // Need to check whether their number and types correspond with function definition
    if (call->call.args.count != 2)
    {
        fprintf(stderr, "ERROR: gen_ord(): incorrect number of arguments passed\n");
        exit(5);
    }
    // types of passed params are stored in symtable
    // TODO: I will leave this here for now, but typechecking shouldnt be needed here
    Symtable* globTable = list->head->data;
    SymtableMember* funcEntry = symtable_get_member(globTable, call->call.name);
    if (!funcEntry)
    {
        fprintf(stderr, "ERROR: gen_ord(): unable to find function \n");
    }

    // TODO: Maybe save the temporary frame that couldve been used before calling this function and before returning, recover it?
    // To do this, there needs to be a tracker on whether there is temporary frame in use - pushing undefined frame is a mistake
    if (tempFrameActive)
    {
        printf("PUSHFRAME\n");
    }
    // Create temporary local variables, maybe no need to mangle their names, since they can live in a local frame
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("DEFVAR LF@index\n");
    // Get their values from stack right to left
    printf("POPS LF@index\n");
    printf("POPS LF@value\n");
    // First, get length of passed value, check if 0 -> return -1 on stack
    // STRLEN needs an extra variable to store length in
    printf("DEFVAR LF@strlen\n");
    printf("STRLEN LF@strlen LF@value\n");
    printf("JUMPIFNEQ CONTINUE%lu int@0 LF@strlen\n", *continueCounter);
    // error state - string is empty
    printf("PUSHS int@-1\n");
    printf("RETURN\n");
    // Create label to jump to and increment counter of "CONTINUE" labels - this counter should be program wide
    printf("LABEL CONTINUE%lu\n", *continueCounter);
    (*continueCounter)++;
    // Check if index is not out of bounds
    printf("DEFVAR LF@outofbounds\n");
    printf("LT LF@outofbounds LF@index int@0\n");
    // If index is greater than zero, continue
    printf("JUMPIFEQ CONTINUE%lu LF@outofbounds bool@false\n", *continueCounter);
    // error state - index is negative
    printf("PUSHS int@-1\n");
    printf("RETURN\n");
    printf("LABEL CONTINUE%lu\n", *continueCounter);
    (*continueCounter)++;
    // If index is less than strlen, its ok
    printf("LT LF@outofbounds LF@index LF@strlen\n");
    printf("JUMPIFEQ CONTINUE%lu LF@outofbounds bool@true\n", *continueCounter);
    // error state - index is greater or equal to strlen
    printf("PUSHS int@-1\n");
    printf("RETURN\n");
    printf("LABEL CONTINUE%lu\n", *continueCounter);
    (*continueCounter)++;
    // Now get the character at index, get its ascii
    printf("DEFVAR LF@result\n");
    printf("STRI2INT LF@result LF@value LF@index\n");
    // Save to stack, pop frame, return
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n"); // deletes used LF
    if (tempFrameActive)
    {
        printf("POPFRAME\n"); // restores previous TF
    }
    printf("RETURN\n");
}

void gen_chr(const AstNode* call, const bool tempFrameActive)
{
    if (call->call.args.count != 1)
    {
        fprintf(stderr, "ERROR: gen_chr(): incorrect number of arguments passed\n");
        exit(5);
    }
    // Potentially save used TF
    if (tempFrameActive)
    {
        printf("PUSHFRAME\n");
    }
    // Create temporary local variables
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@code\n");
    printf("POPS LF@code\n");

    printf("DEFVAR LF@result\n");

    printf("INT2CHAR LF@result LF@code\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    if (tempFrameActive)
    {
        printf("POPFRAME\n");
    }
    printf("RETURN\n");
}

void gen_print(const AstNode* call, size_t* continueCounter, const bool tempFrameActive)
{
    if (call->call.args.count != 1)
    {
        fprintf(stderr, "ERROR: gen_print(): incorrect number of arguments passed\n");
        exit(5);
    }
    // Potentially save used TF
    if (tempFrameActive)
    {
        printf("PUSHFRAME\n");
    }
    // Create temporary local variables
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("POPS LF@value\n");
    // Temp vars to get type of parameter
    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@value\n");
    // TODO: Is this actually needed? Since WRITE doesnt have any return value specified, should it just print nothing
    // TODO: when uninitialized value is passed? Is that even possible here?
    // Type can return empty string when value is not initialized
    printf("DEFVAR LF@strlen\n");
    printf("STRLEN LF@strlen LF@type\n");
    // Check if strlen was 0
    printf("JUMPIFNEQ CONTINUE%lu int@0 LF@strlen\n", *continueCounter);
    // How should i know what to return here?
    printf("PUSHS int@-1\n");
    printf("RETURN\n");
    printf("LABEL CONTINUE%lu\n", *continueCounter);
    (*continueCounter)++;
    // TODO: ENDTODO
    // Check whether passed value is nil -> then it should print out a different string
    printf("DEFVAR LF@compCheck\n");
    printf("EQ LF@compCheck LF@type string@nil\n");
    printf("JUMPIFEQ CONTINUE%lu LF@compCheck bool@true\n", *continueCounter);
    printf("WRITE LF@value\n");
    printf("POPFRAME\n");
    if (tempFrameActive)
    {
        printf("POPFRAME\n");
    }
    printf("RETURN\n");
    printf("LABEL CONTINUE%lu\n", *continueCounter);
    (*continueCounter)++;
    printf("WRITE string@()\n");
    printf("POPFRAME\n");
    if (tempFrameActive)
    {
        printf("POPFRAME\n");
    }
    printf("RETURN\n");
}

//TODO: Refactor this
void gen_tostr(const AstNode* call, size_t* continueCounter, const bool tempFrameActive)
{
    if (call->call.args.count != 1)
    {
        fprintf(stderr, "ERROR: gen_tostr(): incorrect number of arguments passed\n");
        exit(5);
    }
    // Potentially save used TF
    if (tempFrameActive)
    {
        printf("PUSHFRAME\n");
    }
    // Create temporary local variables
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("POPS LF@value\n");
    // Temp vars to get type of parameter
    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@value\n");
    // If value type is nil -> result = ()
    // Int / float -> INT2STR / FLOAT2STR
    // If value type is string -> return parameter
    // If value type is bool -> then i guess return "true"/"false"
    // Now that means 5 labels + ending
    printf("DEFVAR LF@compCheck\n");
    printf("EQ LF@compCheck LF@type string@string\n");
    printf("JUMPIFEQ CONTINUE%lu LF@compCheck bool@false\n", *continueCounter);
    // If parameter was string, do nothing
    printf("POPFRAME\n");
    if (tempFrameActive)
    {
        printf("POPFRAME\n");
    }
    printf("RETURN\n");

    printf("LABEL CONTINUE%lu\n", *continueCounter);
    (*continueCounter)++;
    printf("EQ LF@compCheck LF@type string@nil\n");
    printf("JUMPIFEQ CONTINUE%lu LF@compCheck bool@false\n", *continueCounter);
    // If param was nil / Unit
    printf("PUSHS string@()\n");
    printf("POPFRAME\n");
    if (tempFrameActive)
    {
        printf("POPFRAME\n");
    }
    printf("RETURN\n");

    printf("LABEL CONTINUE%lu\n", *continueCounter);
    (*continueCounter)++;
    printf("EQ LF@compCheck LF@type string@int\n");
    printf("JUMPIFEQ CONTINUE%lu LF@compCheck bool@false\n", *continueCounter);
    // If param was int -> int2str
    printf("DEFVAR LF@result\n");
    printf("INT2STR LF@result LF@value\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    if (tempFrameActive)
    {
        printf("POPFRAME\n");
    }
    printf("RETURN\n");

    printf("LABEL CONTINUE%lu\n", *continueCounter);
    (*continueCounter)++;
    printf("EQ LF@compCheck LF@type string@float\n");
    printf("JUMPIFEQ CONTINUE%lu LF@compCheck bool@false\n", *continueCounter);
    // If param was float -> float2str
    printf("DEFVAR LF@result\n");
    printf("FLOAT2STR LF@result LF@value\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    if (tempFrameActive)
    {
        printf("POPFRAME\n");
    }
    printf("RETURN\n");

    printf("LABEL CONTINUE%lu\n", *continueCounter);
    (*continueCounter)++;
    // Now there shouldnt be anything left but bool, but lets check it anyway for safety
    printf("EQ LF@compCheck LF@type string@bool\n");
    printf("JUMPIFEQ CONTINUE%lu LF@compCheck bool@false\n", (*continueCounter)+1);
    // Check which bool value to return
    printf("EQ LF@compCheck bool@true LF@value\n");
    printf("JUMPIFEQ CONTINUE%lu LF@compCheck bool@true\n", *continueCounter);
    // If bool is false
    printf("PUSHS string@false\n");
    printf("POPFRAME\n");
    if (tempFrameActive)
    {
        printf("POPFRAME\n");
    }
    printf("RETURN\n");
    printf("LABEL CONTINUE%lu\n", *continueCounter);
    (*continueCounter)++;
    // Else it is true
    printf("PUSHS string@true\n");
    printf("POPFRAME\n");
    if (tempFrameActive)
    {
        printf("POPFRAME\n");
    }
    printf("RETURN\n");
    // It should never get here, returns empty string
    printf("LABEL CONTINUE%lu\n", *continueCounter);
    (*continueCounter)++;
    printf("PUSHS string@\n");
    printf("POPFRAME\n");
    if (tempFrameActive)
    {
        printf("POPFRAME\n");
    }
    printf("RETURN\n");
}