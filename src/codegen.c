/**
 * @file codegen.c
 * @brief Code generator part of IFJ26 compiler
 * Project: Compiler IFJ26
 *
 * @author Bartolomej Pechacek <240191>
 */

#include "codegen.h"
#include "ast.h"
#include "linked_list.h"
#include "symtable.h"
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
    READDOUBLE,
    READBOOLEAN
} BuiltInFuncs;

// Since most builtin functions differ in length, easiest way to get something similar to perfect hashing is this
int gen_hash_builtin(const char *str)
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
    case 6:  // subStr
    case 7:  // readInt
    case 8:  // readLine
    case 9:  // strLength
    case 10: // readDouble
    case 11: // readBoolean
        return (int)len - 1;
    default:
        return -1;
    }
}

int gen_start(const AstNode *tree, Symtable *table)
{
    int error = 0;
    size_t continueCounter = 0, ifCounter = 0, whileCounter = 0;
    bool tempFrameActive = false;
    LinkedList *list = list_create_first(table);
    // Go through the whole tree
    // Main can be defined wherever -> first instruction = JUMP main
    // tree passed should be program node containing all function definitions
    if (tree->kind != AST_PROGRAM)
    {
        fprintf(stderr, "ERROR: gen_start(): called on non-program node\n");
        return INTERNAL_ERR;
    }
    printf(".IFJcode26\n");
    printf("DEFVAR GF@discard\n"); // global discard variable
    printf("JUMP MAINFUNCLABEL\n");
    // Builtin functions will generated at the beginning, later just get called. Not ideal, because they get generated
    // even when not needed.
    gen_builtin_funcs(&continueCounter, tempFrameActive);

    error = gen_loop_over_program(tree, list, &continueCounter, &ifCounter, &whileCounter, &tempFrameActive);
    return error;
}

int gen_loop_over_program(const AstNode *program, LinkedList *tableList, size_t *continueCounter, size_t *ifCounter,
                          size_t *whileCounter, bool *tempFrameActive)
{
    const AstList funcDefList = program->program.fns;
    for (size_t i = 0; i < funcDefList.count; i++)
    {
        const AstNode *funcDef = funcDefList.items[i];
        int error = gen_function_header(funcDef, *tempFrameActive);
        if (error)
        {
            return error;
        }
        error = gen_function_body(funcDef, tableList, tempFrameActive, continueCounter, ifCounter, whileCounter);
        if (error)
        {
            return error;
        }
    }
    return 0;
}

int gen_function_header(const AstNode *func, const bool tempFrameActive)
{
    if (func->kind != AST_FN_DEF)
    {
        fprintf(stderr, "ERROR: gen_function_header(): called on non-function node\n");
        return INTERNAL_ERR;
    }
    if (func->fnDef.isMain)
    {
        printf("LABEL MAINFUNCLABEL\n");
    }
    {
        printf("LABEL %s\n", func->fnDef.name);
    }
    // check if temporary frame was in use before
    if (tempFrameActive)
    {
        printf("PUSHFRAME\n");
    }
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    // Params could also be expressions, but here they will already be evaluated
    // Going backwards from last param (leftmost param pushed first)
    for (size_t i = func->fnDef.params.count; i > 0; i--)
    {
        if (func->fnDef.params.items == NULL || func->fnDef.params.items[i - 1] == NULL)
        {
            fprintf(stderr, "ERROR: gen_function_header(): NULL parameter at index %zu\n", i - 1);
            return INTERNAL_ERR;
        }
        const AstNode *param = func->fnDef.params.items[i - 1];
        printf("DEFVAR LF@%s_1\n", param->param.name);
        printf("POPS LF@%s_1\n", param->param.name);
        if (param->param.type->type.base == TYPE_DOUBLE)
        {
            fprintf(stderr,
                    "DEBUG: gen_function_header(): Param type is double, so conversion from int might be needed\n");
            printf("CREATEFRAME\n");
            printf("DEFVAR TF@type\n");
            printf("TYPE TF@type LF@%s_1\n", param->param.name);
            printf("JUMPIFEQ CONTINUE_%s_%zu TF@type string@float\n", func->fnDef.name, i - 1);
            printf("PUSHS LF@%s_1\n", param->param.name);
            printf("INT2FLOATS\n");
            printf("POPS LF@%s_1\n", param->param.name);
            printf("LABEL CONTINUE_%s_%zu\n", func->fnDef.name, i - 1);
        }
    }
    return 0;
}

int gen_define_all_variables(const AstNode *body, LinkedList *tableList, Symtable **definedVars,
                             size_t *continueCounter)
{
    if (body == NULL || tableList == NULL || tableList->head == NULL)
    {
        fprintf(stderr, "ERROR: gen_define_all_variables(): NULL body or tableList\n");
        return INTERNAL_ERR;
    }
    int error = 0;
    size_t stmtCount;
    if (body->kind != AST_BLOCK)
    {
        stmtCount = 1;
    }
    else
    {
        stmtCount = body->block.stmts.count;
    }

    const AstNode *stmt;

    for (size_t i = 0; i < stmtCount; i++)
    {
        if (body->kind != AST_BLOCK)
        {
            stmt = body;
        }
        else
        {
            stmt = body->block.stmts.items[i];
        }

        if (stmt == NULL)
        {
            fprintf(stderr, "ERROR: gen_define_all_variables(): NULL stmt in body\n");
        }

        switch (stmt->kind)
        {
        case AST_VAR_DEF: {
        }
            size_t indent;
            // Get variable indentation to name mangle
            error = gen_find_variable_indentation(stmt->varDef.name, tableList, &indent);
            if (error)
            {
                break;
            }

            // AI Assisted code - same prompt: Heres a code that should generate assembly-like instructions. Those and
            // input language are specified in the second file. Now, with test input, that contains multiple definitions
            // of a variable of the same name, with the same indentation - i.e. in an if - else statement, both paths
            // define their own variable. Since i hoist these definitions to the top of the function, i end up
            // redefining these variables. How can i control this, so that they define only once Build mangled key
            // "name_indent"
            int needed = snprintf(NULL, 0, "%s_%zu", stmt->varDef.name, indent);
            char *mangled = malloc((size_t)needed + 1);
            if (!mangled)
            {
                return INTERNAL_ERR;
            }
            snprintf(mangled, (size_t)needed + 1, "%s_%zu", stmt->varDef.name, indent);
            // Check whether this var was already defined before
            if (symtable_get_member(*definedVars, mangled) == NULL)
            {
                SymtableMember member;
                member.id = mangled;

                symtable_add_member(definedVars, member);
                // Define the variable
                printf("DEFVAR LF@%s\n", mangled);
            }
            free(mangled);
            // END AI Assisted code - continued in gen_function_body
            break;
        case AST_ASSIGN:
            // This can contain variable definition only if it has a multiline block
            if (stmt->assign.value->kind == AST_BLOCK)
            {
                list_prepend(&tableList, stmt->assign.value->block.localSymtable);
                gen_define_all_variables(stmt->assign.value, tableList, definedVars, continueCounter);
                gen_free_first_list(&tableList);
            }
            break;
        case AST_FOR:
            // AI Assisted code: Model: Gemini Neon; Prompt: I added a basic check for 0 step in for loop. How should I
            // go about implementing the generator and guards? (together with context - this file and part of language
            // specification) Hoist hidden end & step vars (unique per AST_FOR node)
            {
            }
            uintptr_t id = (uintptr_t)stmt;
            printf("DEFVAR LF@__for_to_%zx\n", id);
            printf("DEFVAR LF@__for_step_%zx\n", id);
            printf("DEFVAR LF@__for_from_%zx\n", id);

            // Push the for loop's local symtable (containing the control var)
            if (stmt->forStmt.body->kind != AST_BLOCK)
            {
                list_prepend(&tableList, stmt->forStmt.localSymtable);
            }

            // Hoist control variable
            printf("DEFVAR LF@__for_i_%zx\n", id);

            if (symtable_get_member(*definedVars, stmt->forStmt.var) == NULL)
            {
                SymtableMember member;
                member.id = stmt->forStmt.var;

                symtable_add_member(definedVars, member);
                // Define the variable
                printf("DEFVAR LF@%s\n", stmt->forStmt.var);
            }
            // free(stmt->forStmt.var);

            // Recurse into body
            if (stmt->forStmt.body->kind == AST_BLOCK)
            {
                list_prepend(&tableList, stmt->forStmt.body->block.localSymtable);
                gen_define_all_variables(stmt->forStmt.body, tableList, definedVars, continueCounter);
            }
            gen_free_first_list(&tableList);
            break;
        case AST_WHILE:
            if (stmt->whileStmt.body->kind == AST_BLOCK)
            {
                list_prepend(&tableList, stmt->whileStmt.body->block.localSymtable);
                gen_define_all_variables(stmt->whileStmt.body, tableList, definedVars, continueCounter);
                gen_free_first_list(&tableList);
            }
            break;
        case AST_IF:
            // This can contain variable definition only if it has a multiline block
            if (stmt->ifStmt.thenBranch->kind == AST_BLOCK)
            {
                list_prepend(&tableList, stmt->ifStmt.thenBranch->block.localSymtable);
                gen_define_all_variables(stmt->ifStmt.thenBranch, tableList, definedVars, continueCounter);
                gen_free_first_list(&tableList);
            }
            // Else branch the same, but can be NULL
            if (stmt->ifStmt.elseBranch == NULL)
            {
                break;
            }
            if (stmt->ifStmt.elseBranch->kind == AST_BLOCK)
            {
                list_prepend(&tableList, stmt->ifStmt.elseBranch->block.localSymtable);
                gen_define_all_variables(stmt->ifStmt.elseBranch, tableList, definedVars, continueCounter);
                gen_free_first_list(&tableList);
            }
            break;
        case AST_LAMBDA:
            if (stmt->lambda.body->kind == AST_BLOCK)
            {
                list_prepend(&tableList, stmt->lambda.body->block.localSymtable);
                gen_define_all_variables(stmt->lambda.body, tableList, definedVars, continueCounter);
                gen_free_first_list(&tableList);
            }
            break;
        case AST_RETURN:
            fprintf(stderr, "DEBUG: gen_define_all_variables(): Called on return node kind\n");
            break;
        default:
            fprintf(stderr, "DEBUG: gen_define_all_variables(): Called on unknown node kind %d\n", stmt->kind);
            break;
        }
    }

    return error;
}

void gen_free_first_list(LinkedList **tableList)
{
    ListEntry *deletedEntry;
    list_delete_first(tableList, &deletedEntry);
    free(deletedEntry);
}

void gen_free_table_from_list(LinkedList *tableList)
{
    if (tableList->length > 1)
    {
        ListEntry *deletedEntry;
        list_delete_first(&tableList, &deletedEntry);
        symtable_free(deletedEntry->data);
        free(deletedEntry);
    }
}

int gen_statement_or_block(AstNode *node, LinkedList *tableList, size_t *continueCounter, size_t *ifCounter,
                           size_t *whileCounter, DataType retType, bool isInLoop)
{
    int error = 0;
    size_t stmtCount = 1;
    if (node->kind == AST_BLOCK)
    {
        stmtCount = node->block.stmts.count;
    }
    AstNode *statement;
    for (size_t i = 0; i < stmtCount; i++)
    {
        if (node->kind == AST_BLOCK)
        {
            statement = node->block.stmts.items[i];
        }
        else
        {
            statement = node;
            fprintf(stderr, "DEBUG: gen_statement_or_block(): one line function, statement kind: %d\n",
                    statement->kind);
        }
        switch (statement->kind)
        {
        case AST_CALL:
            // function call pushes its result to stack
            error = gen_function_call(statement, tableList, continueCounter, false);
            break;
        case AST_VAR_DEF:
            // defining variable -> DEFVAR with name mangling, init value?
            // TODO: From docs, init can also be another block, in which case, the value assigned to this var is the
            // last statement
            error = gen_defvar(statement, tableList, retType, continueCounter, ifCounter, whileCounter, isInLoop);
            // def -> returns unit
            printf("PUSHS nil@nil\n");
            break;
        case AST_ASSIGN:
            error = gen_assign(statement, tableList, retType, continueCounter, ifCounter, whileCounter);
            // assign -> returns unit
            printf("PUSHS nil@nil\n");
            break;
        case AST_RETURN:
            // This just pushes a value to stack and exits function
            if (statement->ret.value != NULL)
            {
                error = gen_return(statement->ret.value, retType, tableList, continueCounter, false);
                if (retType == TYPE_UNIT)
                {
                    printf("POPS GF@discard\n");
                    printf("PUSHS nil@nil\n");
                }
            }
            else
            {
                // Empty return returns Unit
                printf("PUSHS nil@nil\n");
            }
            gen_function_end(false);
            // gen_free_table_from_list(tableList);
            return error;
        case AST_IF:
            fprintf(stderr, "DEBUG: gen_statement_or_block(): if\n");
            error = gen_if(statement, tableList, continueCounter, ifCounter, whileCounter, retType);
            break;
        case AST_WHILE:
            // TODO: Again, condition to evaluate, then generate code for body
            error = gen_while(statement, tableList, continueCounter, ifCounter, whileCounter, retType);
            // loop -> returns unit
            break;
        case AST_FOR:
            // TODO: differently given condition, but still should be just eval condition -> then block body
            error = gen_for(statement, tableList, continueCounter, ifCounter, whileCounter, retType);
            // loop -> returns unit
            printf("PUSHS nil@nil\n");
            break;
        case AST_ID: {
        }
            size_t indent;
            error = gen_find_variable_indentation(statement->id.name, tableList, &indent);
            if (error)
            {
                break;
            }
            // Got the name and indent, push to stack
            printf("PUSHS LF@%s_%zu\n", statement->id.name, indent);
            break;
        case AST_UNARY:
            fprintf(stderr, "DEBUG: gen_statement_or_block(): unary node\n");
            error = gen_eval_expr(statement, tableList, continueCounter);
            break;
        case AST_BINARY:
            fprintf(stderr, "DEBUG: gen_statement_or_block(): binary node\n");
            error = gen_eval_expr(statement, tableList, continueCounter);
            break;
        case AST_BOOL_LIT:
            printf("PUSHS bool@%s\n", statement->boolLit.value ? "true" : "false");
            break;
        case AST_DOUBLE_LIT:
            printf("PUSHS float@%a\n", statement->doubleLit.value);
            break;
        case AST_INT_LIT:
            printf("PUSHS int@%lld\n", statement->intLit.value);
            break;
        case AST_STRING_LIT: {
        }
            char *lit = gen_string_lit(statement->stringLit.value, &error);
            if (error)
            {
                return error;
            }
            printf("PUSHS string@%s\n", lit);
            free(lit);
            break;
        case AST_UNIT_LIT:
            printf("PUSHS nil@nil\n");
            break;
        default:
            fprintf(stderr, "ERROR: gen_statement_or_block(): unknown statement kind (%d)\n", statement->kind);
            return INTERNAL_ERR;
        } // end switch
        if (error)
        {
            return error;
        }
        // If statement isnt last, its return value gets discarded
        if (i != stmtCount - 1)
        {
            printf("POPS GF@discard\n");
        }
        // If statement is last, return type is double and its type is int, convert
        if (i == stmtCount - 1 && retType == TYPE_DOUBLE)
        {
            printf("CREATEFRAME\n");
            printf("DEFVAR TF@return\n");
            printf("DEFVAR TF@type\n");
            printf("POPS TF@return\n");
            printf("TYPE TF@type TF@return\n");
            printf("JUMPIFEQ CONTINUE_stmt%zu TF@type string@float\n", *continueCounter);
            printf("PUSHS TF@return\n");
            printf("INT2FLOATS\n");
            printf("POPS TF@return\n");
            printf("LABEL CONTINUE_stmt%zu\n", *continueCounter);
            printf("PUSHS TF@return\n");
        }
    } // end for

    return error;
}

int gen_function_body(const AstNode *func, LinkedList *tableList, bool tempFrameActive, size_t *continueCounter,
                      size_t *ifCounter, size_t *whileCounter)
{
    // This should never happen, but just to be sure
    if (func->kind != AST_FN_DEF)
    {
        fprintf(stderr, "ERROR: gen_function_body(): called on non-function node\n");
        return INTERNAL_ERR;
    }
    int error = 0;
    // Function parameters are taken from stack and put into a LF in gen_function_header (which should be the only place
    // this gets called from)
    AstNode *body = func->fnDef.body;
    DataType retType;
    error = gen_find_function_ret_type(func->fnDef.name, tableList, &retType);
    if (error)
    {
        fprintf(stderr, "ERROR: gen_function_body(): cannot find function return type\n");
        return INTERNAL_ERR;
    }

    // One line body function has its local symtable stored elsewhere, than multiline
    if (body->kind != AST_BLOCK)
    {
        fprintf(stderr, "DEBUG: gen_function_body(): one line fn body\n");
        list_prepend(&tableList, func->fnDef.localSymtable);
    }
    else
    {
        fprintf(stderr, "DEBUG: gen_function_body(): block fn body\n");
        list_prepend(&tableList, body->block.localSymtable);
    }

    // AI Assisted code: Model: Gemini Neon; Prompt: Heres a code that should generate assembly-like instructions. Those
    // and input language are specified in the second file. Now, with test input, that contains multiple definitions of
    // a variable of the same name, with the same indentation - i.e. in an if - else statement, both paths define their
    // own variable. Since i hoist these definitions to the top of the function, i end up redefining these variables.
    // How can i control this, so that they define only once
    Symtable *definedVars = symtable_new();
    error = gen_define_all_variables(body, tableList, &definedVars, continueCounter);
    symtable_free(definedVars);

    // All variables defined later in this function will be defined here, later just assigned to
    if (error)
    {
        return error;
    }

    // Loop over statements in block, each could be a different node kind
    error = gen_statement_or_block(body, tableList, continueCounter, ifCounter, whileCounter, retType, false);

    // return Unit if function is main
    if (func->fnDef.isMain)
    {
        printf("PUSHS nil@nil\n");
        printf("EXIT int@0\n");
        gen_free_table_from_list(tableList);
        return error;
    }
    fprintf(stderr, "DEBUG: gen_function_body(): return type is %d\n", retType);
    // return Unit if function is defined as Unit
    if (retType == TYPE_UNIT)
    {
        printf("POPS GF@discard\n");
        printf("PUSHS nil@nil\n");
    }
    gen_function_end(tempFrameActive);
    // Leaving block, pop local table from list and free it immediately, dont pop global table
    gen_free_table_from_list(tableList);
    return error;
}

int gen_function_call(const AstNode *call, LinkedList *tableList, size_t *continueCounter, const bool tempFrameActive)
{
    if (call->kind != AST_CALL)
    {
        fprintf(stderr, "ERROR: gen_function_call(): called on non-call node\n");
        return INTERNAL_ERR;
    }

    // Get function entry from global symbol table - at the end of the linked list
    ListEntry *entry = tableList->head;
    if (!entry) // this should never happen
    {
        fprintf(stderr, "ERROR: gen_function_call(): tableList->head is NULL\n");
        return INTERNAL_ERR;
    }
    while (entry->next != NULL)
    {
        entry = entry->next;
    }
    Symtable *table = entry->data;
    if (!table)
    {
        fprintf(stderr, "ERROR: gen_function_body(): global table is NULL\n");
        return INTERNAL_ERR;
    }

    const SymtableMember *tableEntry = symtable_get_member(table, call->call.name);
    if (tableEntry == NULL)
    {
        fprintf(stderr, "ERROR: gen_function_call(): table entry \"%s\" not found\n", call->call.name);
        return INTERNAL_ERR;
    }

    int error = 0;

    // (Evaluate and) Push parameters to stack
    for (size_t i = 0; i < call->call.args.count; i++)
    {
        if (call->call.args.items == NULL || call->call.args.items[i] == NULL)
        {
            fprintf(stderr, "ERROR: gen_function_call(): NULL argument at index %zu\n", i - 1);
            return INTERNAL_ERR;
        }
        switch (call->call.args.items[i]->kind)
        {
        case AST_CALL:
            // If a function returns value on stack, this should be fine
            // Function gets called, evaluated, its return value is left on stack, so original call can be made.
            error = gen_function_call(call->call.args.items[i], tableList, continueCounter, tempFrameActive);
            break;
        case AST_ID:
            // Variable name in parameter
            // This means variable was already defined, with some value
            // Push variable into stack, by name - which is name mangled
            // So i need to know current level of indent
            {
            }
            size_t indent;
            error = gen_find_variable_indentation(call->call.args.items[i]->id.name, tableList, &indent);
            if (error)
            {
                break;
            }
            // Got the name and indent, push to stack
            printf("PUSHS LF@%s_%zu\n", call->call.args.items[i]->id.name, indent);

            break;
        case AST_UNARY:
            error = gen_eval_expr(call->call.args.items[i], tableList,
                                  continueCounter /*, call->call.args.items[i]->unaryOp.retType*/);
            break;
        case AST_BINARY:
            error = gen_eval_expr(call->call.args.items[i], tableList,
                                  continueCounter /*, call->call.args.items[i]->binaryOp.retType*/);
            break;
        // All literals can be just pushed to stack
        case AST_BOOL_LIT:
            printf("PUSHS bool@%s\n", call->call.args.items[i]->boolLit.value ? "true" : "false");
            break;
        case AST_INT_LIT:
            printf("PUSHS int@%lld\n", call->call.args.items[i]->intLit.value);
            break;
        case AST_DOUBLE_LIT:
            printf("PUSHS float@%a\n", call->call.args.items[i]->doubleLit.value);
            break;
        case AST_STRING_LIT: {
        } // silence warning
            char *strLit = gen_string_lit(call->call.args.items[i]->stringLit.value, &error);
            printf("PUSHS string@%s\n", strLit);
            free(strLit);
            break;
        case AST_UNIT_LIT:
            printf("PUSHS nil@nil\n");
            break;
        default:
            fprintf(stderr, "ERROR: gen_function_call(): unexpected node type passed as a parameter\n");
            return INTERNAL_ERR;
        }
        if (error)
        {
            return error;
        }
    }

    // call function
    printf("CALL %s\n", call->call.name);

    return error;
} // end gen_function_call

void gen_function_end(const bool tempFrameActive)
{
    printf("POPFRAME\n");
    // if (tempFrameActive)
    // {
    //     printf("POPFRAME\n");
    // }
    printf("RETURN\n");
}

int gen_if(const AstNode *ifNode, LinkedList *tableList, size_t *continueCounter, size_t *ifCounter,
           size_t *whileCounter, DataType retType)
{
    if (ifNode == NULL || tableList == NULL || continueCounter == NULL || tableList->head == NULL)
    {
        fprintf(stderr, "ERROR: gen_if(): NULL parameters passed\n");
        return INTERNAL_ERR;
    }
    AstNode *condition = ifNode->ifStmt.cond;
    if (condition == NULL)
    {
        fprintf(stderr, "ERROR: gen_if(): condition is NULL\n");
        return INTERNAL_ERR;
    }
    AstNode *thenBranch = ifNode->ifStmt.thenBranch;
    size_t elseNumber = *ifCounter;
    (*ifCounter)++;
    int error = 0;
    // Pushes condition result to stack
    error = gen_condition(condition, tableList, continueCounter);
    if (error)
    {
        return error;
    }
    // If POPS == true, jump to then statement, else jump else - which could be another if statement but also not exist
    // If false, jump
    printf("PUSHS bool@true\n");
    printf("JUMPIFNEQS IF%zu\n", elseNumber);

    // Condition true
    // Get local table
    Symtable *localTable;
    if (thenBranch->kind == AST_BLOCK)
    {
        fprintf(stderr, "DEBUG: gen_if(): then branch is a block\n");
        localTable = thenBranch->block.localSymtable;
        list_prepend(&tableList, localTable);
    }
    else
    {
        fprintf(stderr, "DEBUG: gen_if(): single line if, so if it doesnt find variable, ifStmt node probably also "
                        "needs local symtable\n");
    }
    // Generate body
    error = gen_statement_or_block(ifNode->ifStmt.thenBranch, tableList, continueCounter, ifCounter, whileCounter,
                                   retType, false);
    // Get rid of local table
    ListEntry *deletedEntry;
    if (thenBranch->kind == AST_BLOCK)
    {
        list_delete_first(&tableList, &deletedEntry);
        symtable_free(deletedEntry->data);
        free(deletedEntry);
    }
    size_t endNumber = *ifCounter;
    (*ifCounter)++;
    // Check if else body exists
    if (ifNode->ifStmt.elseBranch == NULL)
    {
        fprintf(stderr, "DEBUG: gen_if(): Else branch doesnt exist\n");
        printf("LABEL IF%zu\n", elseNumber);
        printf("PUSHS nil@nil\n");
        return error;
    }
    // Jump to the end of if-else
    printf("JUMP IF%zu\n", endNumber);
    // If body generated, label for else
    printf("LABEL IF%zu\n", elseNumber);
    // else if calls gen_if recursively
    if (ifNode->ifStmt.elseBranch->kind == AST_IF)
    {
        error = gen_if(ifNode->ifStmt.elseBranch, tableList, continueCounter, ifCounter, whileCounter, retType);
    }
    else
    {
        // Plain else can again be block or one line statement, thus needs local table
        if (ifNode->ifStmt.elseBranch->kind == AST_BLOCK)
        {
            localTable = ifNode->ifStmt.elseBranch->block.localSymtable;
            list_prepend(&tableList, localTable);
        }
        error = gen_statement_or_block(ifNode->ifStmt.elseBranch, tableList, continueCounter, ifCounter, whileCounter,
                                       retType, false);
        // Get rid of local table if it was a block
        if (ifNode->ifStmt.elseBranch->kind == AST_BLOCK)
        {
            list_delete_first(&tableList, &deletedEntry);
            symtable_free(deletedEntry->data);
            free(deletedEntry);
        }
    }
    printf("LABEL IF%zu\n", endNumber);
    return error;
}

int gen_condition(AstNode *condition, LinkedList *tableList, size_t *continueCounter)
{
    int error = 0;
    // TODO: Short-circuit evaluation
    switch (condition->kind)
    {
    case AST_CALL:
    case AST_UNARY:
    case AST_BINARY:
        error = gen_eval_expr(condition, tableList, continueCounter);
        break;
    case AST_BOOL_LIT:
        printf("PUSHS %s\n", condition->boolLit.value ? "bool@true" : "bool@false");
        break;
    case AST_ID:
        size_t indent;
        error = gen_find_variable_indentation(condition->id.name, tableList, &indent);
        if (error)
        {
            return error;
        }
        printf("CREATEFRAME\n");
        printf("DEFVAR TF@type\n");
        printf("TYPE TF@type LF@%s_%zu\n", condition->id.name, indent);
        printf("JUMPIFEQ CONTINUE%zu TF@type string@bool\n", *continueCounter);
        // Only variables of type bool are supported, error 40 is only a guess here, what should be returned, if
        // variable is of a different type
        printf("EXIT int@40\n");
        printf("LABEL CONTINUE%zu\n", *continueCounter);
        (*continueCounter)++;
        printf("PUSHS LF@%s_%zu\n", condition->id.name, indent);
        break;
    default:
        fprintf(stderr, "ERROR: gen_condition(): unexpected node type passed as a parameter: %d \n", condition->kind);
        return INTERNAL_ERR;
    }
    return error;
}

int gen_while(AstNode *whileNode, LinkedList *tableList, size_t *continueCounter, size_t *ifCounter,
              size_t *whileCounter, DataType retType)
{
    int error = 0;
    if (!whileNode || !tableList || !continueCounter)
    {
        fprintf(stderr, "ERROR: gen_while(): Pointer is NULL\n");
        return INTERNAL_ERR;
    }
    if (whileNode->kind != AST_WHILE)
    {
        fprintf(stderr, "ERROR: gen_while(): unexpected node kind: %d\n", whileNode->kind);
        return INTERNAL_ERR;
    }
    // Label to loop back to
    size_t loopBackNum = *whileCounter;
    printf("LABEL WHILE%zu\n", loopBackNum);
    (*whileCounter)++;
    size_t endLoopNum = *whileCounter;
    (*whileCounter)++;
    // Check condition first
    error = gen_condition(whileNode->whileStmt.cond, tableList, continueCounter);
    if (error)
    {
        return error;
    }
    // If !condition -> jump to end
    printf("PUSHS bool@false\n");
    printf("JUMPIFEQS WHILE%zu\n", endLoopNum);
    // Generate while body
    Symtable *localTable;
    if (whileNode->whileStmt.body->kind == AST_BLOCK)
    {
        fprintf(stderr, "DEBUG: gen_while(): do branch is a block\n");
        localTable = whileNode->whileStmt.body->block.localSymtable;
        list_prepend(&tableList, localTable);
    }
    else
    {
        fprintf(stderr, "DEBUG: gen_while(): single line if, so if it doesnt find variable, while node probably also "
                        "needs local symtable\n");
    }
    // Generate body
    error = gen_statement_or_block(whileNode->whileStmt.body, tableList, continueCounter, ifCounter, whileCounter,
                                   retType, true);
    // Get rid of local table
    ListEntry *deletedEntry;
    if (whileNode->whileStmt.body->kind == AST_BLOCK)
    {
        list_delete_first(&tableList, &deletedEntry);
        symtable_free(deletedEntry->data);
        free(deletedEntry);
    }
    // Body done, jump back to condition
    // Delete default unit return
    printf("POPS GF@discard\n");
    printf("JUMP WHILE%zu\n", loopBackNum);
    // Label to jump to when while ends
    printf("LABEL WHILE%zu\n", endLoopNum);
    // Return Unit
    printf("PUSHS nil@nil\n");
    return error;
}

int gen_for(AstNode *forNode, LinkedList *tableList, size_t *continueCounter, size_t *ifCounter, size_t *whileCounter,
            DataType retType)
{
    int error = 0;
    if (!forNode || !tableList || !continueCounter || !ifCounter || !whileCounter)
    {
        fprintf(stderr, "ERROR: gen_for(): Pointer is NULL\n");
        return INTERNAL_ERR;
    }
    if (forNode->kind != AST_FOR)
    {
        fprintf(stderr, "ERROR: gen_for(): unexpected node kind: %d\n", forNode->kind);
        return INTERNAL_ERR;
    }

    error = gen_eval_expr(forNode->forStmt.to, tableList, continueCounter);
    if (error)
    {
        return INTERNAL_ERR;
    }
    printf("POPS LF@__for_to_%zx\n", (uintptr_t)forNode);

    if (forNode->forStmt.step != NULL)
    {
        error = gen_eval_expr(forNode->forStmt.step, tableList, continueCounter);
        if (error)
        {
            return INTERNAL_ERR;
        }
    }
    else
    {
        printf("PUSHS int@1\n");
    }
    printf("POPS LF@__for_step_%zx\n", (uintptr_t)forNode);

    error = gen_eval_expr(forNode->forStmt.from, tableList, continueCounter);
    if (error)
    {
        return INTERNAL_ERR;
    }
    printf("POPS LF@__for_from_%zx\n", (uintptr_t)forNode);

    printf("CREATEFRAME\n");
    printf("JUMPIFNEQ CONTINUE%zu LF@__for_step_%zx int@0\n", *continueCounter, (uintptr_t)forNode); // Its 0
    printf("EXIT int@40\n");
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;

    size_t loopBackNum = *whileCounter;
    (*whileCounter)++;
    size_t endLoopNum = *whileCounter;
    (*whileCounter)++;
    size_t secondCheck = *whileCounter;
    (*whileCounter)++;
    size_t afterChecks = *whileCounter;
    (*whileCounter)++;

    printf("MOVE LF@__for_i_%zx LF@__for_from_%zx\n", (uintptr_t)forNode, (uintptr_t)forNode);
    printf("LABEL FOR%zu\n", loopBackNum);
    // If step > 0, check if i > to, i >= until - bool inclusive
    printf("CREATEFRAME\n");
    printf("DEFVAR TF@result\n");
    // step < 0 ?
    printf("LT TF@result LF@__for_step_%zx int@0\n", (uintptr_t)forNode);
    printf("JUMPIFEQ FOR%zu TF@result bool@true\n", secondCheck);
    // step is positive -> check if i > to or >= to end the loop
    printf("GT TF@result LF@__for_i_%zx LF@__for_to_%zx\n", (uintptr_t)forNode, (uintptr_t)forNode);
    // Inclusive is true if upper bound is included -> i has to be greater than bound
    if (!forNode->forStmt.inclusive)
    {
        printf("DEFVAR TF@result2\n");
        printf("EQ TF@result2 LF@__for_i_%zx LF@__for_to_%zx\n", (uintptr_t)forNode, (uintptr_t)forNode);
        printf("PUSHS TF@result\n");
        printf("PUSHS TF@result2\n");
        printf("ANDS TF@result\n");
        printf("JUMPIFEQ FOR%zu TF@result bool@true\n", endLoopNum);
    }
    else
    {
        printf("JUMPIFEQ FOR%zu TF@result bool@true\n", endLoopNum);
    }
    printf("JUMP FOR%zu\n", afterChecks);
    // If step < 0, check if i < to, i <= until
    printf("LABEL FOR%zu\n", secondCheck);
    printf("LT TF@result LF@__for_i_%zx LF@__for_to_%zx\n", (uintptr_t)forNode, (uintptr_t)forNode);
    // Inclusive is true if upper bound is included -> i has to be greater than bound
    if (!forNode->forStmt.inclusive)
    {
        printf("DEFVAR TF@result2\n");
        printf("EQ TF@result2 LF@__for_i_%zx LF@__for_to_%zx\n", (uintptr_t)forNode, (uintptr_t)forNode);
        printf("PUSHS TF@result\n");
        printf("PUSHS TF@result2\n");
        printf("ANDS TF@result\n");
        printf("JUMPIFEQ FOR%zu TF@result bool@true\n", endLoopNum);
    }
    else
    {
        printf("JUMPIFEQ FOR%zu TF@result bool@true\n", endLoopNum);
    }

    printf("LABEL FOR%zu\n", afterChecks);
    if (forNode->forStmt.body->kind != AST_BLOCK)
    {
        list_prepend(&tableList, forNode->forStmt.localSymtable);
    }
    else
    {
        list_prepend(&tableList, forNode->forStmt.body->block.localSymtable);
    }
    error = gen_statement_or_block(forNode->forStmt.body, tableList, continueCounter, ifCounter, whileCounter, retType,
                                   true);
    if (error)
    {
        return error;
    }
    gen_free_table_from_list(tableList);

    printf("POPS GF@discard\n");
    printf("ADD LF@__for_i_%zx LF@__for_i_%zx LF@__for_step_%zx\n", (uintptr_t)forNode, (uintptr_t)forNode,
           (uintptr_t)forNode);

    printf("JUMP FOR%zu\n", loopBackNum);
    printf("LABEL FOR%zu\n", endLoopNum);
    return error;
}

int gen_return(AstNode *ret, DataType retType, LinkedList *tableList, size_t *continueCounter, bool tempFrameActive)
{
    int error = 0;
    switch (ret->kind)
    {
    case AST_ID:
        // Push corresponding variable to stack and thats all
        {
        } // empty statement to prevent "Label followed by declaration" warning
        size_t indentCounter = 0;
        error = gen_find_variable_indentation(ret->id.name, tableList, &indentCounter);
        if (error)
        {
            return error;
        }
        if (retType == TYPE_DOUBLE)
        {
            DataType varType;
            error = gen_find_variable_type(ret->id.name, tableList, &varType);
            if (error)
            {
                return error;
            }
            if (varType == TYPE_INT)
            {
                printf("INT2FLOAT LF@%s_%zu LF@%s_%zu\n", ret->id.name, indentCounter, ret->id.name, indentCounter);
            }
        }
        printf("PUSHS LF@%s_%zu\n", ret->id.name, indentCounter);
        // gen_function_end(tempFrameActive);
        break;
    case AST_UNARY:
    case AST_BINARY:
        // Compute expression and push the result
        error = gen_eval_expr(ret, tableList, continueCounter /*, retType*/);
        // gen_function_end(tempFrameActive);
        break;
    case AST_LAMBDA:
        // Lambdas should probably work the same as normal functions -> somewhere the body is generated, variable
        // contains just the label name gen_function_end(tempFrameActive);
        break;
    case AST_BLOCK:
        // here im not sure, whether a block can be after return, doesnt make much sense
        fprintf(stderr, "ERROR: gen_return(): Called on block node\n");
        break;
    case AST_CALL:
        // call the function, return the thing it returned
        error = gen_function_call(ret, tableList, continueCounter, tempFrameActive);
        if (retType == TYPE_DOUBLE)
        {
            DataType fnType;
            error = gen_find_function_ret_type(ret->call.name, tableList, &fnType);
            if (error)
            {
                return error;
            }
            if (fnType == TYPE_INT)
            {
                printf("CREATEFRAME\n");
                printf("DEFVAR TF@callRet\n");
                printf("POPS TF@callRet\n");
                printf("INT2FLOAT TF@callRet TF@callRet\n");
                printf("PUSHS TF@callRet\n");
            }
        }
        // now the returned variable should be pushed on stack and should be safe to end the function
        // gen_function_end(tempFrameActive);
        break;
    // Regarding all literals: Push their value to stack and then end the function
    case AST_BOOL_LIT:
        printf("PUSHS bool@%s\n", ret->boolLit.value ? "true" : "false");
        // gen_function_end(tempFrameActive);
        break;
    case AST_INT_LIT:
        if (retType == TYPE_DOUBLE)
        {
            printf("CREATEFRAME\n");
            printf("DEFVAR TF@intLit\n");
            printf("INT2FLOAT TF@intLit int@%lld\n", ret->intLit.value);
            printf("PUSHS TF@intLit\n");
        }
        else
        {
            printf("PUSHS int@%lld\n", ret->intLit.value);
        }
        // gen_function_end(tempFrameActive);
        break;
    case AST_DOUBLE_LIT:
        printf("PUSHS float@%a\n", ret->doubleLit.value);
        // gen_function_end(tempFrameActive);
        break;
    case AST_STRING_LIT: {
    }
        char *lit = gen_string_lit(ret->stringLit.value, &error);
        printf("PUSHS string@%s\n", lit);
        free(lit);
        // gen_function_end(tempFrameActive);
        break;
    case AST_UNIT_LIT:
        // This probably shouldnt happen, but just to be sure
        printf("PUSHS nil@nil\n");
        // gen_function_end(tempFrameActive);
        break;
    default:
        fprintf(stderr, "ERROR: gen_function_end(): unexpected node type %d passed as a parameter\n", ret->kind);
        return INTERNAL_ERR;
    }
    return error;
}

// TODO: Fix generating variables inside loops
int gen_defvar(const AstNode *varDef, LinkedList *tableList, DataType retType, size_t *continueCounter,
               size_t *ifCounter, size_t *whileCounter, bool isInLoop)
{
    size_t indentCounter = tableList->length - 1;
    if (varDef == NULL)
    {
        fprintf(stderr, "ERROR: gen_defvar(): varDef is NULL\n");
        return INTERNAL_ERR;
    }
    if (tableList == NULL || tableList->head == NULL)
    {
        fprintf(stderr, "ERROR: gen_defvar(): tableList is NULL\n");
        return INTERNAL_ERR;
    }
    char *name = varDef->varDef.name;
    if (name == NULL)
    {
        fprintf(stderr, "ERROR: gen_defvar(): varDef.name is NULL\n");
        return INTERNAL_ERR;
    }
    ListEntry *table = tableList->head;
    if (!table || !table->data)
    {
        fprintf(stderr, "ERROR: gen_defvar(): global table is NULL\n");
        return INTERNAL_ERR;
    }

    // Try to find variable in symtable
    SymtableMember *member;
    do
    {
        member = symtable_get_member(table->data, name);
        if (member != NULL)
            break;
        table = table->next;
        indentCounter--;
    } while (table != NULL);

    if (member == NULL)
    {
        return INTERNAL_ERR;
    }

    // Variable definition should always be inside a function, and every function body generates CREATEFRAME first. So
    // its ok to use LF.
    if (!isInLoop)
    {
        // printf("DEFVAR LF@%s_%zu\n", name, indentCounter);
    }

    int error = 0;
    const AstNode *initVal = varDef->varDef.init;
    DataType defType;
    error = gen_find_variable_type(varDef->varDef.name, tableList, &defType);
    if (error)
    {
        fprintf(stderr, "ERROR: gen_defvar(): cannot find varDef in table\n");
        return error;
    }
    fprintf(stderr, "DEBUG: gen_defvar(): val init kind = %d\n", initVal->kind);
    error = gen_var_rhs(initVal, tableList, defType, retType, name, indentCounter, continueCounter, ifCounter,
                        whileCounter);
    if (error)
    {
        return error;
    }

    return 0;
}

int gen_assign(const AstNode *assign, LinkedList *tableList, DataType retType, size_t *continueCounter,
               size_t *ifCounter, size_t *whileCounter)
{
    if (assign == NULL)
    {
        fprintf(stderr, "ERROR: gen_assign(): assign is NULL\n");
        return INTERNAL_ERR;
    }
    if (tableList == NULL || tableList->head == NULL)
    {
        fprintf(stderr, "ERROR: gen_assign(): tableList is NULL\n");
        return INTERNAL_ERR;
    }
    char *name = assign->assign.name;
    if (name == NULL)
    {
        fprintf(stderr, "ERROR: gen_assign(): assign.name is NULL\n");
        return INTERNAL_ERR;
    }
    ListEntry *table = tableList->head;
    if (!table || !table->data)
    {
        fprintf(stderr, "ERROR: gen_assign(): global table is NULL\n");
        return INTERNAL_ERR;
    }
    size_t indentCounter = tableList->length - 1;
    // Try to find variable in symtable
    SymtableMember *member;
    do
    {
        member = symtable_get_member(table->data, name);
        if (member != NULL)
            break;
        table = table->next;
        indentCounter--;
    } while (table != NULL);

    if (member == NULL)
    {
        return INTERNAL_ERR;
    }
    // Target variable found, get its type
    int error = 0;
    DataType defType;
    error = gen_find_variable_type(assign->assign.name, tableList, &defType);
    if (error)
    {
        fprintf(stderr, "ERROR: gen_assign(): cannot find assign in table\n");
        return error;
    }

    error = gen_var_rhs(assign->assign.value, tableList, defType, retType, name, indentCounter, continueCounter,
                        ifCounter, whileCounter);
    if (error)
    {
        return error;
    }
    return 0;
}

int gen_var_rhs(const AstNode *rhs, LinkedList *tableList, DataType defType, DataType funcRetType, char *name,
                size_t indentCounter, size_t *continueCounter, size_t *ifCounter, size_t *whileCounter)
{
    DataType retType;
    int error = 0;
    switch (rhs->kind)
    {
    case AST_ID:
        // copy value from one to another
        error = gen_find_variable_type(rhs->id.name, tableList, &retType);
        if (error)
        {
            return error;
        }
        size_t retIndentCounter = 0;
        error = gen_find_variable_indentation(rhs->id.name, tableList, &retIndentCounter);
        if (error)
        {
            return error;
        }
        // Check if conversion is needed
        if (defType == TYPE_DOUBLE && retType == TYPE_INT)
        {
            printf("INT2FLOAT LF@%s_%zu LF@%s_%zu\n", name, indentCounter, rhs->id.name, retIndentCounter);
        }
        else
        {
            printf("MOVE LF@%s_%zu LF@%s_%zu\n", name, indentCounter, rhs->id.name, retIndentCounter);
        }
        break;
    case AST_INT_LIT:
        if (defType == TYPE_DOUBLE)
        {
            printf("INT2FLOAT LF@%s_%zu int@%lld\n", name, indentCounter, rhs->intLit.value);
        }
        else
        {
            printf("MOVE LF@%s_%zu int@%lld\n", name, indentCounter, rhs->intLit.value);
        }
        break;
    case AST_DOUBLE_LIT:
        printf("MOVE LF@%s_%zu float@%a\n", name, indentCounter, rhs->doubleLit.value);
        break;
    case AST_BOOL_LIT:
        printf("MOVE LF@%s_%zu bool@%s\n", name, indentCounter, rhs->boolLit.value ? "true" : "false");
        break;
    case AST_STRING_LIT: {
    } // empty statement to prevent warning
        char *lit = gen_string_lit(rhs->stringLit.value, &error);
        if (error)
        {
            return error;
        }
        printf("MOVE LF@%s_%zu string@%s\n", name, indentCounter, lit);
        free(lit);
        break;
    case AST_LAMBDA:
        // Lambda -> variable works as a function call, when defined, save the label to jump to later when invoked
        fprintf(stderr, "WARNING: gen_defvar(): Trying to generate lambda definition\n");
        printf("MOVE LF@%s_%zu string@%s\n", name, indentCounter, name);
        break;
    case AST_UNIT_LIT:
        printf("MOVE LF@%s_%zu nil@nil\n", name, indentCounter);
        break;
    case AST_CALL:
        // call function, return is on stack, pop stack into variable
        error = gen_function_call(rhs, tableList, continueCounter, false);
        if (error)
        {
            return error;
        }
        // if type returned by function is int, and variable is type double, implicit conversion
        error = gen_find_function_ret_type(rhs->call.name, tableList, &retType);
        if (error)
        {
            return error;
        }
        if (retType == TYPE_INT && defType == TYPE_DOUBLE)
        {
            fprintf(stderr, "gen_defvar: Implicit conversion in function call\n");
            printf("CREATEFRAME\n");
            printf("DEFVAR TF@return\n");
            printf("POPS TF@return\n");
            printf("INT2FLOAT LF@%s_%zu TF@return\n", name, indentCounter);
        }
        else
        {
            printf("POPS LF@%s_%zu\n", name, indentCounter);
        }
        break;
    case AST_UNARY:
    case AST_BINARY:
        if (rhs->kind == AST_UNARY)
        {
            retType = rhs->unaryOp.retType;
        }
        else
        {
            retType = rhs->binaryOp.retType;
        }
        // this probably should return value on stack, to be able to save it into a variable here
        error = gen_eval_expr(rhs, tableList, continueCounter /*, retType*/);
        if (error)
        {
            return error;
        }
        if (retType == TYPE_INT && defType == TYPE_DOUBLE)
        {
            fprintf(stderr, "gen_defvar: Implicit conversion in function call\n");
            printf("CREATEFRAME\n");
            printf("DEFVAR TF@return\n");
            printf("POPS TF@return\n");
            printf("INT2FLOAT LF@%s_%zu TF@return\n", name, indentCounter);
        }
        else
        {
            printf("POPS LF@%s_%zu\n", name, indentCounter);
        }
        break;
    case AST_IF:
        error = gen_if(rhs, tableList, continueCounter, ifCounter, whileCounter, funcRetType);
        printf("POPS LF@%s_%zu\n", name, indentCounter);
        break;
    case AST_BLOCK:
        // TODO: generate block, use last statement as return value
        fprintf(stderr, "ERROR: gen_var_rhs(): Trying to generate block definition\n");
        break;
    default:
        fprintf(stderr, "ERROR: gen_var_rhs(): unexpected node type passed as a parameter (type %d)\n", rhs->kind);
        return INTERNAL_ERR;
    }
    return error;
}

int gen_eval_expr(const AstNode *node, LinkedList *tableList, size_t *continueCounter /*, DataType targetType*/)
{
    if (node == NULL)
    {
        fprintf(stderr, "ERROR: gen_eval_expr: node is NULL - this shouldnt happen with a binary/unary node\n");
        return INTERNAL_ERR;
    }
    if (tableList == NULL || continueCounter == NULL)
    {
        return INTERNAL_ERR;
    }
    int error = 0;
    switch (node->kind)
    {
    case AST_BINARY:
        fprintf(stderr, "DEBUG: gen_eval_expr(): Binary node, operator type %d\n", node->binaryOp.operator);
        // Evaluate left side - this should always have a left side, since if it doesnt -> its a literal or func call
        error = gen_eval_expr(node->binaryOp.lNode, tableList, continueCounter /*, targetType*/);
        if (error)
        {
            return error;
        }
        size_t localContinueCounter = *continueCounter;

        if (node->binaryOp.operator == PREC_AND)
        {
            printf("PUSHS bool@false\n");                         // if left side of && is false, skip right side
            printf("JUMPIFNEQS CONTINUE%zu\n", *continueCounter); // cannot be true
            printf("PUSHS bool@false\n");
            printf("JUMP CANEND%zu\n", localContinueCounter); // can still be true
        }
        if (node->binaryOp.operator == PREC_OR)
        {
            printf("PUSHS bool@true\n"); // if left side of || is true, skip right side
            printf("JUMPIFNEQS CONTINUE%zu\n", *continueCounter);
            printf("PUSHS bool@true\n");
            printf("JUMP CANEND%zu\n", localContinueCounter); // can still be true
        }
        if (node->binaryOp.operator == PREC_AND)
        {
            printf("LABEL CONTINUE%zu\n", *continueCounter);
            (*continueCounter)++;
            printf("PUSHS bool@true\n");
        }
        if (node->binaryOp.operator == PREC_OR)
        {
            fprintf(stderr, "DEBUG: gen_eval_expr(): localContinueCounter = %zu, continueCounter = %zu\n",
                    localContinueCounter, *continueCounter);
            printf("LABEL CONTINUE%zu\n", *continueCounter);
            (*continueCounter)++;
            printf("PUSHS bool@false\n");
        }
        // Right
        (*continueCounter)++;
        error = gen_eval_expr(node->binaryOp.rNode, tableList, continueCounter /*, targetType*/);
        if (error)
        {
            return error;
        }
        error = gen_stack_operation(node, node->binaryOp.retType, tableList);
        if (error)
        {
            return error;
        }
        printf("LABEL CANEND%zu\n", localContinueCounter);
        fprintf(stderr, "DEBUG: gen_eval_expr(): localContinueCounter = %zu, continueCounter = %zu\n",
                localContinueCounter, *continueCounter);
        break;
    case AST_UNARY:
        fprintf(stderr, "DEBUG: gen_eval_expr(): Unary node, operator type %d\n", node->unaryOp.operator);
        error = gen_eval_expr(node->unaryOp.expr, tableList, continueCounter /*, targetType*/);
        if (error)
        {
            return error;
        }
        error = gen_stack_operation(node, node->unaryOp.retType, tableList);
        if (error)
        {
            return error;
        }
        break;
    case AST_BOOL_LIT:
        fprintf(stderr, "DEBUG: gen_eval_expr(): Bool literal\n");
        printf("PUSHS bool@%s\n", node->boolLit.value ? "true" : "false");
        break;
    case AST_STRING_LIT:
        fprintf(stderr, "DEBUG: gen_eval_expr(): String literal\n");
        char *lit = gen_string_lit(node->stringLit.value, &error);
        if (error)
        {
            return error;
        }
        printf("PUSHS string@%s\n", lit);
        free(lit);
        break;
    case AST_INT_LIT:
        fprintf(stderr, "DEBUG: gen_eval_expr(): Int literal\n");
        printf("PUSHS int@%lld\n", node->intLit.value);
        // if (targetType == TYPE_DOUBLE)
        // {
        //     printf("INT2FLOATS\n");
        // }
        break;
    case AST_DOUBLE_LIT:
        fprintf(stderr, "DEBUG: gen_eval_expr(): Double literal\n");
        printf("PUSHS float@%a\n", node->doubleLit.value);
        break;
    case AST_CALL:
        fprintf(stderr, "DEBUG: gen_eval_expr(): Function call\n");
        error = gen_function_call(node, tableList, continueCounter, false);
        if (error)
        {
            return error;
        }
        break;
    case AST_ID:
        fprintf(stderr, "DEBUG: gen_eval_expr(): Variable name\n");
        size_t indent;
        error = gen_find_variable_indentation(node->id.name, tableList, &indent);
        if (error)
        {
            return error;
        }
        printf("PUSHS LF@%s_%zu\n", node->id.name, indent);
        break;
    default:
        fprintf(stderr, "ERROR: gen_eval_expr(): Unexpected node type passed as a parameter (type %d)\n", node->kind);
        return INTERNAL_ERR;
    }
    return 0;
}

int gen_stack_operation(const AstNode *operator, DataType retType, LinkedList *tableList)
{
    PrecOp op;
    int error = 0;
    if (operator->kind == AST_BINARY)
    {
        op = operator->binaryOp.operator;

        // Binary operator can act on operands of different types - this can only happen on int-double pair => int gets
        // implicitly converted to double
        AstNode *lNode = operator->binaryOp.lNode;
        AstNode *rNode = operator->binaryOp.rNode;

        bool isLeftInt = false, isRightInt = false;
        error = gen_is_node_type_int(lNode, tableList, &isLeftInt);
        if (error)
        {
            return error;
        }
        error = gen_is_node_type_int(rNode, tableList, &isRightInt);
        if (error)
        {
            return error;
        }

        // If they are not the same type
        if (isLeftInt != isRightInt)
        {
            // One of them has to be int, otherwise type control wouldve caught it
            if (isLeftInt)
            {
                printf("CREATEFRAME\n");
                printf("DEFVAR TF@rightTmp\n");
                printf("POPS TF@rightTmp\n");
                printf("INT2FLOATS\n");
                printf("PUSHS TF@rightTmp\n");
            }
            else
            {
                printf("INT2FLOATS\n");
            }
        }
    } // endif binary operator
    else
    {
        op = operator->unaryOp.operator;
    }
    switch (op)
    {
    case PREC_PLUS:
        if (retType == TYPE_INT || retType == TYPE_DOUBLE)
        {
            printf("ADDS\n");
        }
        else if (retType == TYPE_STRING)
        {
            gen_concatenate_instruction();
        }
        break;
    case PREC_MINUS:
        // Since i dont know in which order does the stack variant of SUBS, Im using the normal ones
        printf("SUBS\n");
        break;
    case PREC_UNARY_MINUS:
        printf("CREATEFRAME\n");
        printf("DEFVAR TF@left\n");
        printf("DEFVAR TF@right\n");
        printf("POPS TF@right\n");
        if (retType == TYPE_INT)
        {
            printf("MOVE TF@left int@0\n");
        }
        else
        {
            printf("MOVE TF@left float@0x0p+0\n");
        }
        printf("DEFVAR TF@result\n");
        // 0 - x = -x
        printf("SUB TF@result TF@left TF@right\n");
        printf("PUSHS TF@result\n");
        break;
    case PREC_STAR:
        printf("MULS\n");
        break;
    case PREC_DIVIDE:
        fprintf(stderr, "DEBUG: gen_stack_operation(): retType = %d\n", retType);
        if (retType == TYPE_INT)
        {
            fprintf(stderr, "DEBUG: gen_stack_operation(): TYPE_INT\n");
            printf("IDIVS\n");
        }
        else
        {
            fprintf(stderr, "DEBUG: gen_stack_operation(): TYPE_DOUBLE\n");
            printf("DIVS\n");
        }
        break;
    case PREC_LESS:
        printf("LTS\n");
        break;
    case PREC_GREATER:
        printf("GTS\n");
        break;
    case PREC_LESS_EQUAL:
        printf("CREATEFRAME\n");
        printf("DEFVAR TF@left\n");
        printf("DEFVAR TF@right\n");
        printf("POPS TF@right\n");
        printf("POPS TF@left\n");

        printf("DEFVAR TF@resultEQ\n");
        printf("DEFVAR TF@resultLT\n");

        printf("EQ TF@resultEQ TF@left TF@right\n");
        printf("LT TF@resultLT TF@left TF@right\n");

        printf("PUSHS TF@resultEQ\n");
        printf("PUSHS TF@resultLT\n");

        printf("ORS\n");
        break;
    case PREC_GREATER_EQUAL:
        printf("CREATEFRAME\n");
        printf("DEFVAR TF@left\n");
        printf("DEFVAR TF@right\n");
        printf("POPS TF@right\n");
        printf("POPS TF@left\n");

        printf("DEFVAR TF@resultEQ\n");
        printf("DEFVAR TF@resultGT\n");

        printf("EQ TF@resultEQ TF@left TF@right\n");
        printf("GT TF@resultGT TF@left TF@right\n");

        printf("PUSHS TF@resultEQ\n");
        printf("PUSHS TF@resultGT\n");

        printf("ORS\n");
        break;
    case PREC_EQUAL:
        printf("EQS\n");
        break;
    case PREC_NOT_EQUAL:
        printf("EQS\n");
        printf("NOTS\n");
        break;
    case PREC_AND:
        printf("ANDS\n");
        break;
    case PREC_OR:
        printf("ORS\n");
        break;
    case PREC_NOT:
        printf("NOTS\n");
        break;
    default:
        fprintf(stderr, "DEBUG: gen_stack_operation() - unexpected operation type: retType = %d\n", retType);
        break;
    }
    return 0;
}

int gen_is_node_type_int(const AstNode *node, LinkedList *tableList, bool *isInt)
{
    int error = 0;
    DataType type;
    switch (node->kind)
    {
        // Only nodes that can have type int: Binary/unary operator, int literal, variable, function call
    case AST_BINARY:
        type = node->binaryOp.retType;
        break;
    case AST_UNARY:
        type = node->unaryOp.retType;
        break;
    case AST_INT_LIT:
        type = TYPE_INT;
        break;
    case AST_ID:
        error = gen_find_variable_type(node->id.name, tableList, &type);
        if (error)
        {
            return error;
        }
        break;
    case AST_CALL:
        error = gen_find_function_ret_type(node->call.name, tableList, &type);
        if (error)
        {
            return error;
        }
        break;
    default: // We dont care about any other types than int, if it is not int, then it doesnt need to be converted
        type = TYPE_NONE;
        break;
    }
    *isInt = type == TYPE_INT;
    return error;
}

void gen_concatenate_instruction(void)
{
    // This will throw out current temporary frame, but it shouldnt be used for anything
    // It has to be done since its unclear whether or not a TF exists
    // This code is for non stack variant
    printf("CREATEFRAME\n");
    printf("DEFVAR TF@left\n");
    printf("DEFVAR TF@right\n");
    printf("POPS TF@right\n");
    printf("POPS TF@left\n");
    printf("DEFVAR TF@result\n");
    printf("CONCAT TF@result TF@left TF@right\n");
    printf("PUSHS TF@result\n");
}

int gen_find_function_ret_type(const char *name, LinkedList *tableList, DataType *retType)
{
    if (tableList == NULL || tableList->head == NULL)
    {
        fprintf(stderr, "ERROR: gen_find_function_ret_type(): tableList is NULL\n");
        return INTERNAL_ERR;
    }
    if (name == NULL)
    {
        fprintf(stderr, "ERROR: gen_find_function_ret_type(): name or indentCounter is NULL\n");
        return INTERNAL_ERR;
    }

    ListEntry *entry = tableList->head;

    while (entry->next != NULL)
    {
        entry = entry->next;
    }

    Symtable *globalTable = entry->data;
    SymtableMember *member = symtable_get_member(globalTable, name);
    if (member == NULL)
    {
        fprintf(stderr, "ERROR: gen_find_variable_indentation(): globalTable member not found\n");
        return INTERNAL_ERR;
    }
    *retType = member->func.returnType;
    return 0;
}

int gen_find_variable_type(const char *name, LinkedList *tableList, DataType *type)
{
    if (tableList == NULL || tableList->head == NULL)
    {
        fprintf(stderr, "ERROR: gen_find_variable_indentation(): tableList is NULL\n");
        return INTERNAL_ERR;
    }
    if (name == NULL)
    {
        fprintf(stderr, "ERROR: gen_find_variable_indentation(): name or indentCounter is NULL\n");
        return INTERNAL_ERR;
    }

    ListEntry *entry = tableList->head;

    while (entry != NULL)
    {
        Symtable *table = entry->data;
        SymtableMember *member = symtable_get_member(table, name);
        if (member)
        {
            *type = member->dataType;
            return 0;
        }
        entry = entry->next;
    }
    fprintf(stderr, "ERROR: gen_find_variable_indentation(): Variable not found\n");
    return INTERNAL_ERR;
}

int gen_find_variable_indentation(const char *name, LinkedList *tableList, size_t *indentCounter)
{
    if (name == NULL || indentCounter == NULL)
    {
        fprintf(stderr, "ERROR: gen_find_variable_indentation(): name or indentCounter is NULL\n");
        return INTERNAL_ERR;
    }
    fprintf(stderr, "DEBUG: gen_find_variable_indentation(): finding variable %s\n", name);
    if (tableList == NULL || tableList->head == NULL)
    {
        fprintf(stderr, "ERROR: gen_find_variable_indentation(): tableList is NULL\n");
        return INTERNAL_ERR;
    }
    // Name mangling variables starts from 0
    *indentCounter = tableList->length - 1;

    ListEntry *entry = tableList->head;

    while (entry != NULL)
    {
        Symtable *table = entry->data;
        if (symtable_get_member(table, name))
        {
            return 0;
        }
        (*indentCounter)--;
        entry = entry->next;
    }
    // If not found
    fprintf(stderr, "ERROR: gen_find_variable_indentation(): Variable %s not found\n", name);
    return INTERNAL_ERR;
}

char *gen_string_lit(const char *lit, int *error)
{
    const size_t len = strlen(lit);
    if (len == 0)
    {
        char *empty = malloc(sizeof(char));
        if (!empty)
        {
            *error = INTERNAL_ERR;
            return NULL;
        }
        empty[0] = '\0';
        return empty;
    }
#define SAFETY_FACTOR 2
    char *result = malloc(len * SAFETY_FACTOR + 1);
    if (!result)
    {
        fprintf(stderr, "ERROR: gen_string_lit(): malloc() failed\n");
        *error = INTERNAL_ERR;
        return NULL;
    }
    size_t newPos = 0;
    size_t newCap = len * SAFETY_FACTOR;
    for (size_t origPos = 0; origPos < len; origPos++)
    {
        // For each char in original literal, at most 5 characters (4+ending) get written.
        // newCap is equal to how many actual chars can be written into result (not counting ending char)
        // Thus newCap - 4 is the actual limit, when to reallocate - underflow!

        if (newPos + 4 > newCap)
        {
            if (newCap < 5)
            {
                newCap = 4;
            }
            char *tmpResult = realloc(result, newCap * SAFETY_FACTOR + 1);
            if (!tmpResult)
            {
                free(result);
                fprintf(stderr, "ERROR: gen_string_lit(): realloc() failed\n");
                *error = INTERNAL_ERR;
                return NULL;
            }
            result = tmpResult;
            newCap = newCap * SAFETY_FACTOR;
        }

        if (lit[origPos] <= 32 || lit[origPos] == 35 || lit[origPos] == 92)
        {
            snprintf(result + newPos, 5, "\\%03d", (unsigned)lit[origPos]); // 5 = 4 characters + ending
            newPos += 4;                                                    // 4 characters written
        }
        else
        {
            result[newPos] = lit[origPos];
            newPos++;
        }
    }
    result[newPos] = '\0';
#undef SAFETY_FACTOR
    return result;
}

void gen_builtin_funcs(size_t *continueCounter, bool tempFrameActive)
{
    gen_ord(continueCounter, tempFrameActive);
    gen_chr(tempFrameActive);
    gen_print(continueCounter, tempFrameActive);
    gen_tostr(continueCounter, tempFrameActive);
    gen_toint(continueCounter, tempFrameActive);
    gen_substr(continueCounter, tempFrameActive);
    gen_readint(continueCounter, tempFrameActive);
    gen_readline(continueCounter, tempFrameActive);
    gen_strlength(tempFrameActive);
    gen_readdouble(continueCounter, tempFrameActive);
    gen_readboolean(continueCounter, tempFrameActive);
}

void gen_builtin_func_header(const size_t expectedNumParams, const bool tempFrameActive, const char *funcName)
{
    // if (call->call.args.count != expectedNumParams)
    // {
    //     fprintf(stderr, "ERROR: %s(): incorrect number of arguments passed\n", funcName);
    //     exit(5);
    // }
    printf("LABEL %s\n", funcName);

    // Maybe save the temporary frame that couldve been used before calling this function and before returning, recover
    // it? To do this, there needs to be a tracker on whether there is temporary frame in use - pushing undefined frame
    // is a mistake
    if (tempFrameActive)
    {
        printf("PUSHFRAME\n");
    }
    // Create local frame
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    // Create temporary local variables, no need to mangle their names, since they can live in a local frame
    for (size_t i = expectedNumParams; i > 0; i--)
    {
        printf("DEFVAR LF@param%zu\n", i);
        printf("POPS LF@param%zu\n", i);
    }
}

void gen_ord(size_t *continueCounter, const bool tempFrameActive)
{
    gen_builtin_func_header(2, tempFrameActive, "ord");
#define value "param1"
#define index "param2"
    // First, get length of passed value, check if 0 -> return -1 on stack
    // STRLEN needs an extra variable to store length in
    printf("DEFVAR LF@strlen\n");
    printf("STRLEN LF@strlen LF@%s\n", value);
    printf("JUMPIFNEQ CONTINUE%zu int@0 LF@strlen\n", *continueCounter);
    // error state - string is empty
    printf("PUSHS int@-1\n");
    gen_function_end(tempFrameActive);
    // Create label to jump to and increment counter of "CONTINUE" labels - this counter should be program wide
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // Check if index is not out of bounds
    printf("DEFVAR LF@outofbounds\n");
    printf("LT LF@outofbounds LF@%s int@0\n", index);
    // If index is greater than zero, continue
    printf("JUMPIFEQ CONTINUE%zu LF@outofbounds bool@false\n", *continueCounter);
    // error state - index is negative
    printf("PUSHS int@-1\n");
    gen_function_end(tempFrameActive);
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // If index is less than strlen, its ok
    printf("LT LF@outofbounds LF@%s LF@strlen\n", index);
    printf("JUMPIFEQ CONTINUE%zu LF@outofbounds bool@true\n", *continueCounter);
    // error state - index is greater or equal to strlen
    printf("PUSHS int@-1\n");
    gen_function_end(tempFrameActive);
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // Now get the character at index, get its ascii
    printf("DEFVAR LF@result\n");
    printf("STRI2INT LF@result LF@%s LF@%s\n", value, index);
    // Save to stack, pop frame, return
    printf("PUSHS LF@result\n");
    gen_function_end(tempFrameActive);
#undef value
#undef index
}

void gen_chr(const bool tempFrameActive)
{
    gen_builtin_func_header(1, tempFrameActive, "chr");

    printf("DEFVAR LF@result\n");

    printf("INT2CHAR LF@result LF@param1\n");
    printf("PUSHS LF@result\n");
    gen_function_end(tempFrameActive);
}

void gen_print(size_t *continueCounter, const bool tempFrameActive)
{
    gen_builtin_func_header(1, tempFrameActive, "print");
    // Temp vars to get type of parameter
    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@param1\n");
    // TODO: Is this actually needed? Since WRITE doesnt have any return value specified, should it just print nothing
    // TODO: when uninitialized value is passed? Is that even possible here?
    // Type can return empty string when value is not initialized
    printf("DEFVAR LF@strlen\n");
    printf("STRLEN LF@strlen LF@type\n");
    // Check if strlen was 0
    printf("JUMPIFNEQ CONTINUE%zu int@0 LF@strlen\n", *continueCounter);
    // How should i know what to return here?
    printf("PUSHS nil@nil\n");
    gen_function_end(tempFrameActive);
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // TODO: ENDTODO
    // Check whether passed value is nil -> then it should print out a different string
    printf("DEFVAR LF@compCheck\n");
    printf("EQ LF@compCheck LF@type string@nil\n");
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@true\n", *continueCounter);
    printf("WRITE LF@param1\n");
    printf("PUSHS nil@nil\n");
    gen_function_end(tempFrameActive);
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    printf("WRITE string@()\n");
    printf("PUSHS nil@nil\n");
    gen_function_end(tempFrameActive);
}

void gen_tostr(size_t *continueCounter, const bool tempFrameActive)
{
    gen_builtin_func_header(1, tempFrameActive, "toStr");
    // Temp vars to get type of parameter
    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@param1\n");
    // If value type is nil -> result = ()
    // Int / float -> INT2STR / FLOAT2STR
    // If value type is string -> return parameter
    // If value type is bool -> then i guess return "true"/"false"
    // Now that means 5 labels + ending
    printf("DEFVAR LF@compCheck\n");
    printf("EQ LF@compCheck LF@type string@string\n");
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@false\n", *continueCounter);
    // If parameter was string, push it back on stack
    printf("PUSHS LF@param1\n");
    gen_function_end(tempFrameActive);

    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    printf("EQ LF@compCheck LF@type string@nil\n");
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@false\n", *continueCounter);
    // If param was nil / Unit
    printf("PUSHS string@()\n");
    gen_function_end(tempFrameActive);

    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    printf("EQ LF@compCheck LF@type string@int\n");
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@false\n", *continueCounter);
    // If param was int -> int2str
    printf("DEFVAR LF@result\n");
    printf("INT2STR LF@result LF@param1\n");
    printf("PUSHS LF@result\n");
    gen_function_end(tempFrameActive);

    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    printf("EQ LF@compCheck LF@type string@float\n");
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@false\n", *continueCounter);
    // If param was float -> float2str
    printf("DEFVAR LF@result\n");
    printf("FLOAT2STR LF@result LF@param1\n");
    printf("PUSHS LF@result\n");
    gen_function_end(tempFrameActive);

    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // Now there shouldnt be anything left but bool, but lets check it anyway for safety
    printf("EQ LF@compCheck LF@type string@bool\n");
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@false\n", (*continueCounter) + 1);
    // Check which bool value to return
    printf("EQ LF@compCheck bool@true LF@param1\n");
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@true\n", *continueCounter);
    // If bool is false
    printf("PUSHS string@false\n");
    gen_function_end(tempFrameActive);
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // Else it is true
    printf("PUSHS string@true\n");
    gen_function_end(tempFrameActive);
    // It should never get here, returns empty string
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    printf("PUSHS string@\n");
    gen_function_end(tempFrameActive);
}

void gen_toint(size_t *continueCounter, const bool tempFrameActive)
{
    // Prepare local frame, get param
    gen_builtin_func_header(1, tempFrameActive, "toInt");
    // Check whether param is of type double
    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@param1\n");
    // This should accept only double, but int can be implicitly converted to double
    // In this case -> if it is int, push it back on stack and return
    printf("JUMPIFNEQ CONTINUE%zu LF@type string@int\n", *continueCounter);
    printf("PUSHS LF@param1\n");
    gen_function_end(tempFrameActive);

    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    printf("DEFVAR LF@result\n");
    printf("FLOAT2INT LF@result LF@param1\n");
    printf("PUSHS LF@result\n");
    gen_function_end(tempFrameActive);
}

void gen_substr(size_t *continueCounter, const bool tempFrameActive)
{
#define value "param1"
#define start "param2"
#define end "param3"
    gen_builtin_func_header(3, tempFrameActive, "subStr");
    // Check for error 40
    printf("DEFVAR LF@compCheck\n");
    // Is start less than 0?
    printf("LT LF@compCheck LF@%s int@0\n", start);
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@false\n", *continueCounter);
    printf("EXIT int@40\n");
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // Is end less than 0?
    printf("LT LF@compCheck LF@%s int@0\n", end);
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@false\n", *continueCounter);
    printf("EXIT int@40\n");
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // Is start greater than end?
    printf("GT LF@compCheck LF@%s LF@%s\n", start, end);
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@false\n", *continueCounter);
    printf("EXIT int@40\n");
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // Is start greater or equal to strlen? -> Is start less than strlen?
    printf("DEFVAR LF@strlen\n");
    printf("STRLEN LF@strlen LF@%s\n", value);
    printf("LT LF@compCheck LF@%s LF@strlen\n", start);
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@true\n", *continueCounter);
    printf("EXIT int@40\n");
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // Is end greater than strlen?
    printf("GT LF@compCheck LF@%s LF@strlen\n", end);
    printf("JUMPIFEQ CONTINUE%zu LF@compCheck bool@false\n", *continueCounter);
    printf("EXIT int@40\n");
    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // Is start equal to end? -> Return empty string
    printf("JUMPIFNEQ CONTINUE%zu LF@%s LF@%s\n", *continueCounter, start, end);
    printf("PUSHS string@\n");
    gen_function_end(tempFrameActive);
    // input checks complete

    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    // loop over the input string, start->end, GETCHAR - save the char, then CONCAT
    printf("DEFVAR LF@result\n");
    printf("DEFVAR LF@char\n");
    // Get first char
    printf("GETCHAR LF@result LF@%s LF@%s\n", value, start);
    // Increase start value and check
    printf("ADD LF@%s LF@%s int@1\n", start, start);
    printf("LT LF@compCheck LF@%s LF@%s\n", start, end);
    // Jump to end if it already reached end
    printf("JUMPIFEQ ENDLOOPSUBSTR LF@compCheck bool@false\n");
    // Otherwise start looping
    printf("LABEL LOOPSUBSTR\n");
    printf("GETCHAR LF@char LF@%s LF@%s\n", value, start);
    printf("CONCAT LF@result LF@result LF@char\n");
    // increase start, check if it is less than end, if yes, loop again
    printf("ADD LF@%s LF@%s int@1\n", start, start);
    printf("LT LF@compCheck LF@%s LF@%s\n", start, end);
    printf("JUMPIFEQ LOOPSUBSTR LF@compCheck bool@true\n");
    printf("LABEL ENDLOOPSUBSTR\n");
    // loop ends -> return on stack and end
    printf("PUSHS LF@result\n");
    gen_function_end(tempFrameActive);
#undef value
#undef start
#undef end
}

void gen_readvalue(size_t *continueCounter, const bool tempFrameActive, const char *type, const char *defaultValue,
                   const char *name)
{

    gen_builtin_func_header(0, tempFrameActive, name);
    printf("DEFVAR LF@result\n");
    printf("READ LF@result %s\n", type);
    // result can be nil -> in that case return default value
    printf("JUMPIFNEQ CONTINUE%zu LF@result nil@nil\n", *continueCounter);
    printf("PUSHS %s@%s\n", type, defaultValue);
    gen_function_end(tempFrameActive);

    printf("LABEL CONTINUE%zu\n", *continueCounter);
    (*continueCounter)++;
    printf("PUSHS LF@result\n");
    gen_function_end(tempFrameActive);
}

void gen_readint(size_t *continueCounter, const bool tempFrameActive)
{
    gen_readvalue(continueCounter, tempFrameActive, "int", "0", "readInt");
}

void gen_readline(size_t *continueCounter, const bool tempFrameActive)
{
    gen_readvalue(continueCounter, tempFrameActive, "string", "", "readLine");
}

void gen_readdouble(size_t *continueCounter, const bool tempFrameActive)
{
    gen_readvalue(continueCounter, tempFrameActive, "float", "0x0p+0", "readDouble");
}

void gen_readboolean(size_t *continueCounter, const bool tempFrameActive)
{
    gen_readvalue(continueCounter, tempFrameActive, "bool", "false", "readBoolean");
}

void gen_strlength(const bool tempFrameActive)
{
    gen_builtin_func_header(1, tempFrameActive, "strLength");
    printf("DEFVAR LF@result\n");
    printf("STRLEN LF@result LF@param1\n");
    printf("PUSHS LF@result\n");
    gen_function_end(tempFrameActive);
}