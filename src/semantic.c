/**
 * @file semantic.c
 * @brief Semantic analyzer for IFJ26
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

#include "semantic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "linked_list.h"

// AI-assisted code
// Prompt: "Projdi nase predchozi chaty o semantic.c a najdi casti,
// se kterymi jsi mi pomahal. Vzdy mi posli konkretni misto v kodu
// a komentar, kde bude na prvnim radku AI-assisted code a na druhem
// Prompt s mym dotazem. Ja si to zkontroluji, vlozim do kodu a napisu "dalsi",
// pokud to bude sedet. Takto postupne projdeme cely semantic.c a pridame vsude
// me prompty, kde chybi, co jsme spolu resili."

// AI-assisted code
// Prompt: "Pojdme krok po kroku implementovat semantic.c a semantic.h podle
// navrhu kapitana a oficialni specifikace, zacneme globalni tabulkou a
// vestavenymi funkcemi"

// parameter types for builtin functions
static DataType printParams[] = {TYPE_ANY};
static DataType toStrParams[] = {TYPE_ANY};
static DataType toIntParams[] = {TYPE_DOUBLE};
static DataType strLengthParams[] = {TYPE_STRING};
static DataType subStrParams[] = {TYPE_STRING, TYPE_INT, TYPE_INT};
static DataType ordParams[] = {TYPE_STRING, TYPE_INT};
static DataType chrParams[] = {TYPE_INT};

// adds one builtin function to the global symbol table
static int add_builtin(Symtable **table, char *name, DataType returnType, DataType *paramTypes, int numOfParams)
{
    // create new symbol table member
    SymtableMember member = {0};

    member.id = name;
    member.dataType = TYPE_FUNC;

    // save information about the function
    member.func.expectedReturnType = returnType;
    member.func.returnType = returnType;
    member.func.paramTypes = paramTypes;
    member.func.numOfParams = numOfParams;
    member.func.isDefined = true;
    member.func.isBuiltIn = true;

    // add function to the table
    const int error = symtable_add_member(table, member);
    if (error != 0)
    {
        return error;
    }

    return 0;
}

// adds all builtin functions to the global symbol table
static int add_builtins(Symtable **table)
{
    int error;

    error = add_builtin(table, "print", TYPE_UNIT, printParams, 1);
    if (error != 0)
        return error;

    error = add_builtin(table, "readLine", TYPE_STRING, NULL, 0);
    if (error != 0)
        return error;

    error = add_builtin(table, "readInt", TYPE_INT, NULL, 0);
    if (error != 0)
        return error;

    error = add_builtin(table, "readDouble", TYPE_DOUBLE, NULL, 0);
    if (error != 0)
        return error;

    error = add_builtin(table, "toStr", TYPE_STRING, toStrParams, 1);
    if (error != 0)
        return error;

    error = add_builtin(table, "toInt", TYPE_INT, toIntParams, 1);
    if (error != 0)
        return error;

    error = add_builtin(table, "strLength", TYPE_INT, strLengthParams, 1);
    if (error != 0)
        return error;

    error = add_builtin(table, "subStr", TYPE_STRING, subStrParams, 3);
    if (error != 0)
        return error;

    error = add_builtin(table, "ord", TYPE_INT, ordParams, 2);
    if (error != 0)
        return error;

    error = add_builtin(table, "chr", TYPE_STRING, chrParams, 1);
    if (error != 0)
        return error;

    error = add_builtin(table, "readBoolean", TYPE_BOOLEAN, NULL, 0);
    if (error != 0)
        return error;

    return 0;
}

// AI-assisted code
// Prompt: "Pridej prvni pruchod semantiky pres uzivatelske funkce, kontrolu
// duplicit a pravidel pro main podle specifikace."

// adds one user function to the global symbol table
static int add_user_function(Symtable **table, AstNode *function)
{
    // create new function member
    SymtableMember member = {0};

    member.id = function->fnDef.name;
    member.dataType = TYPE_FUNC;
    member.func.numOfParams = function->fnDef.params.count;
    member.func.isDefined = true;
    member.func.isBuiltIn = false;

    // save return type if it is specified
    if (function->fnDef.retType != NULL)
    {
        member.func.returnType = function->fnDef.retType->type.base;
        member.func.expectedReturnType = function->fnDef.retType->type.base;
    }
    else
    {
        // return type will be determined later
        member.func.returnType = TYPE_NONE;
        member.func.expectedReturnType = TYPE_NONE;
    }

    member.func.paramTypes = calloc(member.func.numOfParams, sizeof(DataType));

    for (size_t i = 0; i < function->fnDef.params.count; i++) // add param types to symbol table
    {
        const DataType paramType = function->fnDef.params.items[i]->param.type->type.base;

        switch (paramType)
        {
        case TYPE_NONE:
            member.func.paramTypes[i] = TYPE_NONE;
            break;
        case TYPE_INT:
            member.func.paramTypes[i] = TYPE_INT;
            break;
        case TYPE_DOUBLE:
            member.func.paramTypes[i] = TYPE_DOUBLE;
            break;
        case TYPE_STRING:
            member.func.paramTypes[i] = TYPE_STRING;
            break;
        case TYPE_UNIT:
            member.func.paramTypes[i] = TYPE_UNIT;
            break;
        case TYPE_BOOLEAN:
            member.func.paramTypes[i] = TYPE_BOOLEAN;
            break;
        case TYPE_FUNC:
            member.func.paramTypes[i] = TYPE_FUNC;
            break;
        default:
            member.func.paramTypes[i] = TYPE_NONE;
            break;
        }
    }

    // add function to the global table
    const int error = symtable_add_member(table, member);
    if (error != 0)
    {
        return error;
    }

    return 0;
}

// AI-assisted code
// Prompt: "Pridej pruchod vsemi funkcemi programu, ktery je ulozi do
// globalni tabulky a zkontroluje duplicity a pravidla pro main"

// collects all user functions from the program
static int collect_functions(AstNode *program)
{
    int mainCount = 0;

    // go through all functions in the program
    for (size_t i = 0; i < program->program.fns.count; i++)
    {
        AstNode *function = program->program.fns.items[i];

        // check if the function name is already used
        if (symtable_get_member(program->program.globalSymtable, function->fnDef.name) != NULL)
        {
            return 4;
        }

        // check rules for main function
        if (function->fnDef.isMain)
        {
            mainCount++;

            // only one main function is allowed
            if (mainCount > 1)
            {
                return 4;
            }

            // main cannot have parameters
            if (function->fnDef.params.count != 0)
            {
                return 5;
            }

            // main must return unit
            if (function->fnDef.retType != NULL && function->fnDef.retType->type.base != TYPE_UNIT)
            {
                return 6;
            }
        }

        // add function to the global table
        int error = add_user_function(&program->program.globalSymtable, function);

        if (error != 0)
        {
            return error;
        }
    }

    // program must contain main function
    if (mainCount == 0)
    {
        return 3;
    }

    return 0;
}

// AI-assisted code
// Prompt: "Pridej do semantiky pro kazdou funkci vlastni tabulku promennych
// a uloz do ni jeji parametry tak, aby se nedaly menit"

// stores function types for local variables
typedef struct FunctionTypeBinding
{
    char *id;
    AstNode *type;
    struct FunctionTypeBinding *next;
} FunctionTypeBinding;

// stores information needed during semantic analysis
typedef struct
{
    // whole program
    AstNode *program;

    // global function table
    Symtable *global;

    // currently active local scopes
    LinkedList *scopes;

    // function that is currently being checked
    AstNode *currentFunction;

    // tells if analysis is currently inside lambda
    bool insideLambda;

    FunctionTypeBinding *functionTypes;

    bool dependencyOOM;

} SemanticContext;

// AI-assisted code
// Prompt: "Pridej funkci, ktera bude hledat promennou ve vsech aktivnich
// tabulkach a pokud ji nenajde, tak vrati NULL"

// searches for variable from the innermost scope outwards
static SymtableMember *find_variable(SemanticContext *context, char *name)
{
    // start in the innermost scope
    ListEntry *entry = context->scopes->head;

    while (entry != NULL)
    {
        Symtable *table = entry->data;

        // try to find variable in this scope
        SymtableMember *member = symtable_get_member(table, name);

        if (member != NULL)
        {
            return member;
        }

        // continue with outer scope
        entry = entry->next;
    }

    return NULL;
}

// AI-assisted code
// Prompt: "Pridej podporu pro volani lambda funkci ulozenych v promennych
// a kontroluj pocet a typy jejich argumentu"

// finds the type of a local function variable
static AstNode *find_local_function_type(SemanticContext *context, SymtableMember *member)
{
    if (member == NULL || member->dataType != TYPE_FUNC)
    {
        return NULL;
    }

    for (FunctionTypeBinding *binding = context->functionTypes; binding != NULL; binding = binding->next)
    {
        if (binding->id == member->id)
        {
            return binding->type;
        }
    }

    return NULL;
}

// AI-assisted code
// Prompt: "Pridej podporu pro volani lambda funkci ulozenych v promennych
// a kontroluj pocet a typy jejich argumentu"

// saves the type of a local function variable
static int save_local_function_type(SemanticContext *context, char *name, AstNode *type)
{
    SymtableMember *member = find_variable(context, name);

    if (member == NULL || member->dataType != TYPE_FUNC || type == NULL || type->kind != AST_TYPE ||
        type->type.base != TYPE_FUNC)
    {
        return 99;
    }

    FunctionTypeBinding *binding = malloc(sizeof(FunctionTypeBinding));

    if (binding == NULL)
    {
        return 99;
    }

    binding->id = member->id;
    binding->type = type;
    binding->next = context->functionTypes;
    context->functionTypes = binding;

    return 0;
}

// AI-assisted code
// Prompt: "Uprav uvolnovani lokalnich tabulek tak, aby se s nimi
// odstranily i ulozene typy funkci a nezustavaly v pameti"

// removes function types belonging to a scope before it is freed
static void free_temporary_scope(SemanticContext *context, Symtable *table)
{
    if (table == NULL)
    {
        return;
    }

    for (size_t i = 0; i < table->capacity; i++)
    {
        char *id = table->members[i].id;

        if (id == NULL)
        {
            continue;
        }

        FunctionTypeBinding **current = &context->functionTypes;

        while (*current != NULL)
        {
            FunctionTypeBinding *binding = *current;

            if (binding->id == id)
            {
                *current = binding->next;
                free(binding);
            }
            else
            {
                current = &binding->next;
            }
        }
    }

    symtable_free(table);
}

// AI-assisted code
// Prompt: "Pridej pomocnou funkci pro vyhledani uzivatelske
// funkce podle jejiho nazvu v AST"

// searches for user function definition
static AstNode *find_user_function(SemanticContext *context, char *name)
{
    if (context == NULL || context->program == NULL)
    {
        return NULL;
    }

    for (size_t i = 0; i < context->program->program.fns.count; i++)
    {
        AstNode *function = context->program->program.fns.items[i];

        if (function != NULL && function->kind == AST_FN_DEF && strcmp(function->fnDef.name, name) == 0)
        {
            return function;
        }
    }

    return NULL;
}

// AI-assisted code
// Prompt: "Pridej zjistovani typu funkce ulozene v promenne
// nebo vracene z volani jine funkce"

// finds the full type of a function returned by a value or a call
static AstNode *infer_function_value_type(SemanticContext *context, AstNode *expression)
{
    if (expression == NULL)
    {
        return NULL;
    }

    if (expression->kind == AST_ID)
    {
        SymtableMember *member = find_variable(context, expression->id.name);
        return find_local_function_type(context, member);
    }

    if (expression->kind == AST_CALL)
    {
        AstNode *resultType = NULL;
        SymtableMember *member = find_variable(context, expression->call.name);

        if (member != NULL)
        {
            AstNode *calleeType = find_local_function_type(context, member);

            if (calleeType != NULL)
            {
                resultType = calleeType->type.ret;
            }
        }
        else
        {
            AstNode *function = find_user_function(context, expression->call.name);

            if (function != NULL)
            {
                resultType = function->fnDef.retType;
            }
        }

        if (resultType != NULL && resultType->kind == AST_TYPE && resultType->type.base == TYPE_FUNC)
        {
            return resultType;
        }
    }

    return NULL;
}

// AI-assisted code
// Prompt: "Uprav kontrolu rekurze tak, aby se rozlisovaly globalni
// funkce a lokalni promenne se stejnym nazvem"

// tracks local names that hide global functions
typedef struct ShadowedName
{
    const char *name;
    const struct ShadowedName *next;
} ShadowedName;

// checks if a name is hidden by a local variable
static bool has_shadowed_name(const ShadowedName *names, const char *name)
{
    for (const ShadowedName *item = names; item != NULL; item = item->next)
    {
        if (strcmp(item->name, name) == 0)
        {
            return true;
        }
    }

    return false;
}

static bool reaches_function_scoped(SemanticContext *context, AstNode *node, char *targetName, bool *visited,
                                    const ShadowedName *names);

// AI-assisted code
// Prompt: "Uprav kontrolu rekurze tak, aby se braly v uvahu
// i parametry funkce a nepletly se s globalnimi funkcemi"

// checks a function body with its parameters in scope
static bool reaches_function_body(SemanticContext *context, AstNode *function, char *targetName, bool *visited)
{
    size_t count = function->fnDef.params.count;

    if (count == 0)
    {
        return reaches_function_scoped(context, function->fnDef.body, targetName, visited, NULL);
    }

    ShadowedName *parameters = calloc(count, sizeof(ShadowedName));

    if (parameters == NULL)
    {
        context->dependencyOOM = true;
        return false;
    }

    const ShadowedName *names = NULL;

    for (size_t i = 0; i < count; i++)
    {
        parameters[i].name = function->fnDef.params.items[i]->param.name;
        parameters[i].next = names;
        names = &parameters[i];
    }

    bool reached = reaches_function_scoped(context, function->fnDef.body, targetName, visited, names);

    free(parameters);
    return reached;
}

// AI-assisted code
// Prompt: "Pridej kontrolu prime a neprime rekurze a vyzaduj navratovy typ funkce"

// follows function calls while respecting local variables
static bool reaches_function_scoped(SemanticContext *context, AstNode *node, char *targetName, bool *visited,
                                    const ShadowedName *names)
{
    if (node == NULL || context->dependencyOOM)
    {
        return false;
    }

    if (node->kind == AST_CALL)
    {
        if (!has_shadowed_name(names, node->call.name))
        {
            if (strcmp(node->call.name, targetName) == 0)
            {
                return true;
            }

            AstNode *calledFunction = find_user_function(context, node->call.name);

            if (calledFunction != NULL)
            {
                size_t functionIndex = context->program->program.fns.count;

                for (size_t i = 0; i < context->program->program.fns.count; i++)
                {
                    if (context->program->program.fns.items[i] == calledFunction)
                    {
                        functionIndex = i;
                        break;
                    }
                }

                if (functionIndex < context->program->program.fns.count && !visited[functionIndex])
                {
                    visited[functionIndex] = true;

                    if (reaches_function_body(context, calledFunction, targetName, visited))
                    {
                        return true;
                    }
                }
            }
        }

        for (size_t i = 0; i < node->call.args.count; i++)
        {
            if (reaches_function_scoped(context, node->call.args.items[i], targetName, visited, names))
            {
                return true;
            }
        }

        return false;
    }

    if (node->kind == AST_BLOCK)
    {
        size_t count = node->block.stmts.count;

        if (count == 0)
        {
            return false;
        }

        ShadowedName *locals = calloc(count, sizeof(ShadowedName));

        if (locals == NULL)
        {
            context->dependencyOOM = true;
            return false;
        }

        const ShadowedName *current = names;

        for (size_t i = 0; i < count; i++)
        {
            AstNode *statement = node->block.stmts.items[i];

            if (reaches_function_scoped(context, statement, targetName, visited, current))
            {
                free(locals);
                return true;
            }

            // AI-assisted code
            // Prompt: "Uprav kontrolu rekurze tak, aby se lokalni promenne
            // braly v uvahu az po jejich definici"

            // variable is visible only after its definition
            if (statement->kind == AST_VAR_DEF)
            {
                locals[i].name = statement->varDef.name;
                locals[i].next = current;
                current = &locals[i];
            }
        }

        free(locals);
        return false;
    }

    if (node->kind == AST_VAR_DEF)
    {
        return reaches_function_scoped(context, node->varDef.init, targetName, visited, names);
    }

    if (node->kind == AST_ASSIGN)
    {
        return reaches_function_scoped(context, node->assign.value, targetName, visited, names);
    }

    if (node->kind == AST_RETURN)
    {
        return reaches_function_scoped(context, node->ret.value, targetName, visited, names);
    }

    if (node->kind == AST_IF)
    {
        if (reaches_function_scoped(context, node->ifStmt.cond, targetName, visited, names))
        {
            return true;
        }

        if (reaches_function_scoped(context, node->ifStmt.thenBranch, targetName, visited, names))
        {
            return true;
        }

        return reaches_function_scoped(context, node->ifStmt.elseBranch, targetName, visited, names);
    }

    if (node->kind == AST_WHILE)
    {
        if (reaches_function_scoped(context, node->whileStmt.cond, targetName, visited, names))
        {
            return true;
        }

        return reaches_function_scoped(context, node->whileStmt.body, targetName, visited, names);
    }

    // AI-assisted code
    // Prompt: "Uprav kontrolu rekurze u cyklu for, aby se jeho ridici
    // promenna nepletla s globalni funkci se stejnym nazvem"

    if (node->kind == AST_FOR)
    {
        if (reaches_function_scoped(context, node->forStmt.from, targetName, visited, names) ||
            reaches_function_scoped(context, node->forStmt.to, targetName, visited, names) ||
            reaches_function_scoped(context, node->forStmt.step, targetName, visited, names))
        {
            return true;
        }

        ShadowedName loopVariable = {node->forStmt.var, names};

        for (size_t i = 0; i < node->forStmt.guards.count; i++)
        {
            if (reaches_function_scoped(context, node->forStmt.guards.items[i], targetName, visited, &loopVariable))
            {
                return true;
            }
        }

        return reaches_function_scoped(context, node->forStmt.body, targetName, visited, &loopVariable);
    }

    // AI-assisted code
    // Prompt: "Uprav kontrolu rekurze tak, aby fungovala i uvnitr lambd
    // a nezamenovala jejich parametry za globalni funkce"

    if (node->kind == AST_LAMBDA)
    {
        size_t count = node->lambda.params.count;

        if (count == 0)
        {
            return reaches_function_scoped(context, node->lambda.body, targetName, visited, NULL);
        }

        ShadowedName *parameters = calloc(count, sizeof(ShadowedName));

        if (parameters == NULL)
        {
            context->dependencyOOM = true;
            return false;
        }

        // lambda parameters hide global functions
        const ShadowedName *current = NULL;

        for (size_t i = 0; i < count; i++)
        {
            parameters[i].name = node->lambda.params.items[i]->param.name;
            parameters[i].next = current;
            current = &parameters[i];
        }

        bool reached = reaches_function_scoped(context, node->lambda.body, targetName, visited, current);

        free(parameters);
        return reached;
    }

    // AI-assisted code
    // Prompt: "Uprav kontrolu rekurze tak, aby poznala i odkaz na funkci
    // bez jejiho zavolani a nezamenila ji s lokalni promennou"

    if (node->kind == AST_ID && !has_shadowed_name(names, node->id.name) &&
        find_user_function(context, node->id.name) != NULL)
    {
        return strcmp(node->id.name, targetName) == 0;
    }

    if (node->kind == AST_BINARY)
    {
        if (reaches_function_scoped(context, node->binaryOp.lNode, targetName, visited, names))
        {
            return true;
        }

        return reaches_function_scoped(context, node->binaryOp.rNode, targetName, visited, names);
    }

    if (node->kind == AST_UNARY)
    {
        return reaches_function_scoped(context, node->unaryOp.expr, targetName, visited, names);
    }

    return false;
}

// AI-assisted code
// Prompt: "Pridej kontrolu prime a neprime rekurze a vyzaduj navratovy typ funkce"

// checks that recursive functions have explicit return type
static int check_recursive_return_types(SemanticContext *context)
{
    size_t functionCount = context->program->program.fns.count;

    for (size_t i = 0; i < functionCount; i++)
    {
        AstNode *function = context->program->program.fns.items[i];

        if (function->fnDef.retType != NULL)
        {
            continue;
        }

        bool *visited = calloc(functionCount, sizeof(bool));

        if (visited == NULL)
        {
            return 99;
        }

        visited[i] = true;

        bool recursive = reaches_function_body(context, function, function->fnDef.name, visited);

        free(visited);

        if (context->dependencyOOM)
        {
            return 99;
        }

        if (recursive)
        {
            return 6;
        }
    }

    return 0;
}

// AI-assisted code
// Prompt: "Pridej kontrolu, jestli promenna existuje, a pokud ne,
// tak vrat chybu 3. Hledej ji i v ostatnich aktivnich tabulkach"

// checks if identifier refers to an existing variable
static int check_identifier(SemanticContext *context, AstNode *identifier)
{
    if (identifier == NULL || identifier->kind != AST_ID)
    {
        return 99;
    }

    // variable must already exist in one of active scopes
    if (find_variable(context, identifier->id.name) == NULL)
    {
        return 3;
    }

    return 0;
}

static bool types_compatible(DataType expected, DataType actual);
static int get_expression_type(SemanticContext *context, AstNode *expression, DataType *type);
static int check_function_call(SemanticContext *context, AstNode *call);
static int get_if_expression_type(SemanticContext *context, AstNode *statement, DataType *type);
static int check_lambda_expression(SemanticContext *context, AstNode *lambda, AstNode *expectedType,
                                   DataType *bodyType);
static int check_function_value(SemanticContext *context, AstNode *expression, AstNode *expectedType);
static int check_function_argument_value(SemanticContext *context, AstNode *argument, AstNode *expectedType);
static int infer_lambda_full_type(SemanticContext *context, AstNode *lambda, AstNode **fullType);

// AI-assisted code
// Prompt: "Uprav kontrolu promennych tak, aby fungovala i ve vyrazech,
// napr. x + 5, x * y nebo -x"

// checks identifiers used inside an expression
static int check_expression_identifiers(SemanticContext *context, AstNode *expression)
{
    if (expression == NULL)
    {
        return 0;
    }

    // check variable identifier
    if (expression->kind == AST_ID)
    {
        return check_identifier(context, expression);
    }

    // check both sides of binary expression
    if (expression->kind == AST_BINARY)
    {
        int error = check_expression_identifiers(context, expression->binaryOp.lNode);

        if (error != 0)
        {
            return error;
        }

        return check_expression_identifiers(context, expression->binaryOp.rNode);
    }

    // check expression inside unary operation
    if (expression->kind == AST_UNARY)
    {
        return check_expression_identifiers(context, expression->unaryOp.expr);
    }

    // check function call
    if (expression->kind == AST_CALL)
    {
        return check_function_call(context, expression);
    }

    // literals do not contain variables
    return 0;
}

// AI-assisted code
// Prompt: "Pridej do semantiky kontrolu volani funkci, zda funkce existuje a zda
// sedi pocet argumentu"

// checks function call
static int check_function_call(SemanticContext *context, AstNode *call)
{
    if (call == NULL || call->kind != AST_CALL)
    {
        return 99;
    }

    // AI-assisted code
    // Prompt: "Pridej podporu pro volani lambda funkci ulozenych v promennych
    // a kontroluj pocet a typy jejich argumentu"

    // local function variables can also be called
    SymtableMember *local = find_variable(context, call->call.name);

    if (local != NULL)
    {
        AstNode *functionType = find_local_function_type(context, local);

        if (functionType == NULL || functionType->type.ret == NULL)
        {
            return 3;
        }

        if (call->call.args.count != functionType->type.params.count)
        {
            return 5;
        }

        for (size_t i = 0; i < call->call.args.count; i++)
        {
            AstNode *argument = call->call.args.items[i];
            AstNode *expected = functionType->type.params.items[i];

            if (expected != NULL && expected->kind == AST_TYPE && expected->type.base == TYPE_FUNC)
            {
                int error = check_function_argument_value(context, argument, expected);

                if (error != 0)
                {
                    return error;
                }

                continue;
            }

            int error = check_expression_identifiers(context, argument);

            if (error != 0)
            {
                return error;
            }

            DataType actual = TYPE_NONE;
            error = get_expression_type(context, argument, &actual);

            if (error != 0)
            {
                return error;
            }

            if (expected == NULL || expected->kind != AST_TYPE)
            {
                return 99;
            }

            if (!types_compatible(expected->type.base, actual))
            {
                return 5;
            }
        }

        return 0;
    }

    // function must exist in the global table
    SymtableMember *function = symtable_get_member(context->global, call->call.name);

    if (function == NULL || function->dataType != TYPE_FUNC)
    {
        return 3;
    }

    // number of arguments must match
    if (call->call.args.count != function->func.numOfParams)
    {
        return 5;
    }

    AstNode *userFunction = NULL;

    // find definition of user function
    if (!function->func.isBuiltIn)
    {
        userFunction = find_user_function(context, call->call.name);

        if (userFunction == NULL)
        {
            return 99;
        }
    }

    // AI-assisted code
    // Prompt: "Pridej kontrolu typu argumentu pri volani funkci,
    // aby odpovidaly typum jejich parametru"

    // check all arguments
    for (size_t i = 0; i < call->call.args.count; i++)
    {
        AstNode *argument = call->call.args.items[i];

        if (!function->func.isBuiltIn)
        {
            AstNode *parameter = userFunction->fnDef.params.items[i];

            if (parameter != NULL && parameter->kind == AST_PARAM && parameter->param.type != NULL &&
                parameter->param.type->type.base == TYPE_FUNC)
            {
                int error = check_function_argument_value(context, argument, parameter->param.type);

                if (error != 0)
                {
                    return error;
                }

                continue;
            }
        }

        int error = check_expression_identifiers(context, argument);

        if (error != 0)
        {
            return error;
        }

        DataType argumentType = TYPE_NONE;

        error = get_expression_type(context, argument, &argumentType);

        if (error != 0)
        {
            return error;
        }

        DataType expectedType = TYPE_NONE;

        // Builtin parameter types are stored in the global table
        if (function->func.isBuiltIn)
        {
            expectedType = function->func.paramTypes[i];
        }
        else
        {
            AstNode *parameter = userFunction->fnDef.params.items[i];

            if (parameter == NULL || parameter->kind != AST_PARAM || parameter->param.type == NULL ||
                parameter->param.type->kind != AST_TYPE)
            {
                return 99;
            }

            expectedType = parameter->param.type->type.base;
        }

        // AI-assisted code
        // Prompt: "Uprav kontrolu argumentu funkci tak, aby parametr
        // typu TYPE_ANY mohl prijmout jakykoliv datovy typ"

        // any accepts every type
        if (expectedType == TYPE_ANY)
        {
            continue;
        }

        // argument type must match parameter type
        if (!types_compatible(expectedType, argumentType))
        {
            return 5;
        }
    }

    return 0;
}

// AI-assisted code
// Prompt: "Rozsir kontrolu typu i na matematicke, porovnavaci a logicke
// operatory, aby spatne kombinace typu vracely chybu 6"

// checks if type is numeric
static bool is_numeric_type(DataType type)
{
    return type == TYPE_INT || type == TYPE_DOUBLE;
}

// AI-assisted code
// Prompt: "Pridej kontrolu typu pri vytvareni val a var, aby se overilo,
// ze hodnota odpovida typu promenne, a pokud typ chybi, tak ho zjisti"

// checks if two types can be used together
static bool types_compatible(DataType expected, DataType actual)
{
    if (expected == actual)
    {
        return true;
    }

    // int can be converted to double
    if (expected == TYPE_DOUBLE && actual == TYPE_INT)
    {
        return true;
    }

    return false;
}

// AI-assisted code
// Prompt: "Pridej kontrolu typu pri vytvareni val a var, aby se overilo,
// ze hodnota odpovida typu promenne, a pokud typ chybi, tak ho zjisti"

// gets type of an expression
static int get_expression_type(SemanticContext *context, AstNode *expression, DataType *type)
{
    if (expression == NULL || type == NULL)
    {
        return 99;
    }

    if (expression->kind == AST_INT_LIT)
    {
        *type = TYPE_INT;
        return 0;
    }

    if (expression->kind == AST_DOUBLE_LIT)
    {
        *type = TYPE_DOUBLE;
        return 0;
    }

    if (expression->kind == AST_STRING_LIT)
    {
        *type = TYPE_STRING;
        return 0;
    }

    if (expression->kind == AST_UNIT_LIT)
    {
        *type = TYPE_UNIT;
        return 0;
    }

    if (expression->kind == AST_BOOL_LIT)
    {
        *type = TYPE_BOOLEAN;
        return 0;
    }

    if (expression->kind == AST_ID)
    {
        SymtableMember *member = find_variable(context, expression->id.name);

        if (member == NULL)
        {
            return 3;
        }

        *type = member->dataType;
        return 0;
    }

    if (expression->kind == AST_CALL)
    {
        SymtableMember *local = find_variable(context, expression->call.name);

        if (local != NULL)
        {
            AstNode *functionType = find_local_function_type(context, local);

            if (functionType == NULL || functionType->type.ret == NULL)
            {
                return 3;
            }

            *type = functionType->type.ret->type.base;
            return 0;
        }

        SymtableMember *function = symtable_get_member(context->global, expression->call.name);

        if (function == NULL || function->dataType != TYPE_FUNC)
        {
            return 3;
        }

        *type = function->func.returnType;
        return 0;
    }

    // AI-assisted code
    // Prompt: "Uprav zjistovani typu vyrazu tak, aby se kontrolovaly
    // i lambda funkce a jejich typ byl TYPE_FUNC"

    if (expression->kind == AST_LAMBDA)
    {
        DataType bodyType = TYPE_NONE;
        int error = check_lambda_expression(context, expression, NULL, &bodyType);

        if (error != 0)
        {
            return error;
        }

        *type = TYPE_FUNC;
        return 0;
    }

    if (expression->kind == AST_IF)
    {
        return get_if_expression_type(context, expression, type);
    }

    // AI-assisted code
    // Prompt: "Rozsir kontrolu typu i na matematicke, porovnavaci a logicke
    // operatory, aby spatne kombinace typu vracely chybu 6"

    if (expression->kind == AST_UNARY)
    {
        DataType exprType = TYPE_NONE;

        int error = get_expression_type(context, expression->unaryOp.expr, &exprType);

        if (error != 0)
        {
            return error;
        }

        // unary plus and minus work only with numbers
        if (expression->unaryOp.operator == PREC_PLUS || expression->unaryOp.operator == PREC_UNARY_MINUS)
        {
            if (!is_numeric_type(exprType))
            {
                return 6;
            }

            *type = exprType;
            expression->unaryOp.retType = *type;
            return 0;
        }

        // AI-assisted code
        // Prompt: "Pridej kontrolu logickych operatoru, aby fungovaly
        // jen s hodnotami typu Boolean"

        // logical not works only with boolean
        if (expression->unaryOp.operator == PREC_NOT)
        {
            if (exprType != TYPE_BOOLEAN)
            {
                return 6;
            }

            *type = TYPE_BOOLEAN;
            expression->unaryOp.retType = *type;
            return 0;
        }

        return 99;
    }

    // AI-assisted code
    // Prompt: "Rozsir typovou kontrolu binarnich operatoru, aby se
    // kontrolovaly typy obou stran a spravne se urcil typ vysledku"

    if (expression->kind == AST_BINARY)
    {
        DataType leftType = TYPE_NONE;
        DataType rightType = TYPE_NONE;

        int error = get_expression_type(context, expression->binaryOp.lNode, &leftType);

        if (error != 0)
        {
            return error;
        }

        error = get_expression_type(context, expression->binaryOp.rNode, &rightType);

        if (error != 0)
        {
            return error;
        }

        PrecOp operator = expression->binaryOp.operator;

        // plus can also join two strings
        if (operator == PREC_PLUS)
        {
            if (leftType == TYPE_STRING && rightType == TYPE_STRING)
            {
                *type = TYPE_STRING;
                expression->binaryOp.retType = *type;
                return 0;
            }

            if (!is_numeric_type(leftType) || !is_numeric_type(rightType))
            {
                return 6;
            }

            if (leftType == TYPE_DOUBLE || rightType == TYPE_DOUBLE)
            {
                *type = TYPE_DOUBLE;
            }
            else
            {
                *type = TYPE_INT;
            }
            expression->binaryOp.retType = *type;
            return 0;
        }

        // other arithmetic operators work only with numbers
        if (operator == PREC_MINUS || operator == PREC_STAR || operator == PREC_DIVIDE)
        {
            if (!is_numeric_type(leftType) || !is_numeric_type(rightType))
            {
                return 6;
            }

            if (leftType == TYPE_DOUBLE || rightType == TYPE_DOUBLE)
            {
                *type = TYPE_DOUBLE;
            }
            else
            {
                *type = TYPE_INT;
            }
            expression->binaryOp.retType = *type;
            return 0;
        }

        // ordered comparison works with numbers or two strings
        if (operator == PREC_LESS || operator == PREC_LESS_EQUAL || operator == PREC_GREATER ||
            operator == PREC_GREATER_EQUAL)
        {
            bool numeric = is_numeric_type(leftType) && is_numeric_type(rightType);
            bool strings = leftType == TYPE_STRING && rightType == TYPE_STRING;

            if (!numeric && !strings)
            {
                return 6;
            }

            *type = TYPE_BOOLEAN;
            expression->binaryOp.retType = *type;
            return 0;
        }

        // equality works with same types or two numeric types or null on one side
        if (operator == PREC_EQUAL || operator == PREC_NOT_EQUAL)
        {
            const bool sameType = leftType == rightType;
            const bool numeric = is_numeric_type(leftType) && is_numeric_type(rightType);
            const bool onlyOneNull = (leftType == TYPE_UNIT && rightType != TYPE_UNIT) ||
                                     (rightType == TYPE_UNIT && leftType != TYPE_UNIT); // a == NULL

            if (!sameType && !numeric && !onlyOneNull)
            {
                return 6;
            }

            *type = TYPE_BOOLEAN;
            expression->binaryOp.retType = *type;
            return 0;
        }

        // AI-assisted code
        // Prompt: "Pridej kontrolu logickych operatoru, aby fungovaly
        // jen s hodnotami typu Boolean"

        // logical operators require boolean values
        if (operator == PREC_AND || operator == PREC_OR)
        {
            if (leftType != TYPE_BOOLEAN || rightType != TYPE_BOOLEAN)
            {
                return 6;
            }

            *type = TYPE_BOOLEAN;
            expression->binaryOp.retType = *type;
            return 0;
        }

        return 99;
    }

    *type = TYPE_NONE;

    return 0;
}

// AI-assisted code
// Prompt: "Pridej kontrolu prirazeni do promenne, aby se overilo,
// ze existuje a ze se neda menit val nebo parametr funkce"

// checks assignment target and its value
static int check_assignment(SemanticContext *context, AstNode *assignment)
{
    if (assignment == NULL || assignment->kind != AST_ASSIGN)
    {
        return 99;
    }

    // target variable must already exist
    SymtableMember *member = find_variable(context, assignment->assign.name);

    if (member == NULL)
    {
        return 7;
    }

    // assignment is allowed only to var
    if (!member->var.isModifiable)
    {
        return 7;
    }

    // AI-assisted code
    // Prompt: "Uprav prirazovani funkci do promennych, aby se kontrolovalo
    // jestli jejich parametry a navratove typy odpovidaji"

    // check the full type when assigning a function
    if (member->dataType == TYPE_FUNC)
    {
        AstNode *expectedType = find_local_function_type(context, member);

        if (expectedType == NULL)
        {
            return 6;
        }

        int error = check_function_value(context, assignment->assign.value, expectedType);

        if (error == 5)
        {
            return 6;
        }

        return error;
    }

    // check variables used on the right side
    int error = check_expression_identifiers(context, assignment->assign.value);

    if (error != 0)
    {
        return error;
    }

    // AI-assisted code
    // Prompt: "Pridej typovou kontrolu prirazeni podle typu promenne a hodnoty na
    // prave strane"

    // get type of the assigned value
    DataType valueType = TYPE_NONE;

    error = get_expression_type(context, assignment->assign.value, &valueType);

    if (error != 0)
    {
        return error;
    }

    // assigned value must have a known type
    if (valueType == TYPE_NONE || member->dataType == TYPE_NONE)
    {
        return 6;
    }

    // assigned value must be compatible with variable type
    if (!types_compatible(member->dataType, valueType))
    {
        return 6;
    }

    return 0;
}

// AI-assisted code
// Prompt: "Pridej kontrolu return podle navratoveho typu funkce"

// checks return value against function return type
static int check_return(SemanticContext *context, AstNode *returnStatement)
{
    if (context == NULL || returnStatement == NULL || returnStatement->kind != AST_RETURN)
    {
        return 99;
    }

    // AI-assisted code
    // Prompt: "Uprav kontrolu return tak, aby se nesmel pouzivat
    // uvnitr lambda funkci a vratila se semanticka chyba"

    // return is not allowed inside a lambda
    if (context->insideLambda)
    {
        return 10;
    }

    if (context->currentFunction == NULL || context->currentFunction->kind != AST_FN_DEF)
    {
        return 99;
    }

    // return requires explicit function return type
    if (context->currentFunction->fnDef.retType == NULL)
    {
        return 6;
    }

    DataType expectedType = context->currentFunction->fnDef.retType->type.base;

    // bare return is allowed only in unit function
    if (returnStatement->ret.value == NULL)
    {
        if (expectedType != TYPE_UNIT)
        {
            return 6;
        }

        return 0;
    }

    // AI-assisted code
    // Prompt: "Uprav kontrolu return tak, aby se pri vraceni funkce
    // overilo jestli odpovida ocekavanemu typu"

    // a returned function must match the complete function type
    if (expectedType == TYPE_FUNC)
    {
        int error = check_function_value(context, returnStatement->ret.value, context->currentFunction->fnDef.retType);

        if (error == 5)
        {
            return 6;
        }

        return error;
    }

    // check returned expression
    int error = check_expression_identifiers(context, returnStatement->ret.value);

    if (error != 0)
    {
        return error;
    }

    DataType returnType = TYPE_NONE;

    error = get_expression_type(context, returnStatement->ret.value, &returnType);

    if (error != 0)
    {
        return error;
    }

    // unit function ignores returned value
    if (expectedType == TYPE_UNIT)
    {
        return 0;
    }

    // returned value must match function return type
    if (!types_compatible(expectedType, returnType))
    {
        return 6;
    }

    return 0;
}

static bool statement_ends_with_return(AstNode *statement);

// AI-assisted code
// Prompt: "Pridej kontrolu, jestli obe vetve if konci return,
// a to i kdyz je uvnitr dalsi if"

// checks if block always ends with return
static bool block_ends_with_return(AstNode *block)
{
    if (block == NULL || block->kind != AST_BLOCK || block->block.stmts.count == 0)
    {
        return false;
    }

    AstNode *lastStatement = block->block.stmts.items[block->block.stmts.count - 1];

    return statement_ends_with_return(lastStatement);
}

// AI-assisted code
// Prompt: "Pridej kontrolu, jestli obe vetve if konci return,
// a to i kdyz je uvnitr dalsi if"

// checks if statement always ends with return
static bool statement_ends_with_return(AstNode *statement)
{
    if (statement == NULL)
    {
        return false;
    }

    if (statement->kind == AST_RETURN)
    {
        return true;
    }

    if (statement->kind == AST_IF)
    {
        // both branches must exist
        if (statement->ifStmt.thenBranch == NULL || statement->ifStmt.elseBranch == NULL)
        {
            return false;
        }

        bool thenReturns = false;
        bool elseReturns = false;

        if (statement->ifStmt.thenBranch->kind == AST_BLOCK)
        {
            thenReturns = block_ends_with_return(statement->ifStmt.thenBranch);
        }
        else
        {
            thenReturns = statement_ends_with_return(statement->ifStmt.thenBranch);
        }

        if (statement->ifStmt.elseBranch->kind == AST_BLOCK)
        {
            elseReturns = block_ends_with_return(statement->ifStmt.elseBranch);
        }
        else
        {
            elseReturns = statement_ends_with_return(statement->ifStmt.elseBranch);
        }

        return thenReturns && elseReturns;
    }

    return false;
}

// AI-assisted code
// Prompt: "Pridej kontrolu, jestli posledni vyraz ve funkci odpovida
// jejimu navratovemu typu, i kdyz tam neni napsany return"

// checks implicit return value of function body
static int check_function_body_result(SemanticContext *context, AstNode *function)
{
    if (context == NULL || function == NULL || function->kind != AST_FN_DEF)
    {
        return 99;
    }

    // inferred return types are handled separately
    if (function->fnDef.retType == NULL)
    {
        return 0;
    }

    if (function->fnDef.body == NULL)
    {
        return 99;
    }

    DataType expectedType = function->fnDef.retType->type.base;

    // AI-assisted code
    // Prompt: "Pridej kontrolu navratoveho typu u typovane
    // jednorradkove funkce"

    // check one-line function body
    if (function->fnDef.body->kind != AST_BLOCK)
    {

        // AI-assisted code
        // Prompt: "Uprav kontrolu navratove hodnoty tak, aby funkce mohla
        // vracet jinou funkci i bez return a kontroloval se jeji typ"

        if (expectedType == TYPE_FUNC)
        {
            int error = check_function_value(context, function->fnDef.body, function->fnDef.retType);

            if (error == 5)
            {
                return 6;
            }

            return error;
        }

        int error = check_expression_identifiers(context, function->fnDef.body);

        if (error != 0)
        {
            return error;
        }

        DataType resultType = TYPE_NONE;

        error = get_expression_type(context, function->fnDef.body, &resultType);

        if (error != 0)
        {
            return error;
        }

        // unit function ignores body result
        if (expectedType == TYPE_UNIT)
        {
            return 0;
        }

        if (resultType == TYPE_NONE)
        {
            return 6;
        }

        if (!types_compatible(expectedType, resultType))
        {
            return 6;
        }

        return 0;
    }

    // unit function can ignore block result
    if (expectedType == TYPE_UNIT)
    {
        return 0;
    }

    AstNode *body = function->fnDef.body;

    // direct return already determines the function result
    for (size_t i = 0; i < body->block.stmts.count; i++)
    {
        if (body->block.stmts.items[i]->kind == AST_RETURN)
        {
            return 0;
        }
    }

    if (body->block.stmts.count == 0)
    {
        return 6;
    }

    AstNode *lastStatement = body->block.stmts.items[body->block.stmts.count - 1];

    // return in both if branches was already checked
    if (expectedType == TYPE_FUNC && lastStatement->kind == AST_IF && statement_ends_with_return(lastStatement))
    {
        return 0;
    }

    // AI-assisted code
    // Prompt: "Uprav kontrolu navratove hodnoty tak, aby funkce mohla
    // vracet jinou funkci i bez return a kontroloval se jeji typ"

    if (expectedType == TYPE_FUNC)
    {
        int error = check_function_value(context, lastStatement, function->fnDef.retType);

        if (error == 5)
        {
            return 6;
        }

        return error;
    }

    // last if can return a value or end with returns in every branch
    if (lastStatement->kind == AST_IF)
    {
        if (statement_ends_with_return(lastStatement))
        {
            return 0;
        }

        DataType resultType = TYPE_NONE;
        int error = get_if_expression_type(context, lastStatement, &resultType);

        if (error != 0)
        {
            return error;
        }

        if (!types_compatible(expectedType, resultType))
        {
            return 6;
        }

        return 0;
    }

    DataType resultType = TYPE_NONE;

    // these statements produce unit
    if (lastStatement->kind == AST_VAR_DEF || lastStatement->kind == AST_ASSIGN || lastStatement->kind == AST_WHILE ||
        lastStatement->kind == AST_FOR)
    {
        resultType = TYPE_UNIT;
    }
    else
    {
        int error = get_expression_type(context, lastStatement, &resultType);

        if (error != 0)
        {
            return error;
        }
    }

    if (resultType == TYPE_NONE)
    {
        return 6;
    }

    if (!types_compatible(expectedType, resultType))
    {
        return 6;
    }

    return 0;
}

// AI-assisted code
// Prompt: "Uprav semantiku tak, aby se dal zjistit navratovy typ
// funkce i podle toho co vraci jednotlive vetve if"

// gets the result type of a statement ending an if branch
static int get_if_branch_type(SemanticContext *context, AstNode *statement, DataType *type)
{
    if (statement == NULL)
    {
        return 99;
    }

    if (statement->kind == AST_BLOCK)
    {
        if (statement->block.stmts.count == 0 || statement->block.localSymtable == NULL)
        {
            return 99;
        }

        list_prepend(&context->scopes, statement->block.localSymtable);

        AstNode *lastStatement = statement->block.stmts.items[statement->block.stmts.count - 1];
        int error = get_if_branch_type(context, lastStatement, type);

        ListEntry *entry;
        list_delete_first(&context->scopes, &entry);
        return error;
    }

    if (statement->kind == AST_IF)
    {
        DataType thenType = TYPE_NONE;
        DataType elseType = TYPE_UNIT;

        int error = get_if_branch_type(context, statement->ifStmt.thenBranch, &thenType);

        if (error != 0)
        {
            return error;
        }

        if (statement->ifStmt.elseBranch != NULL)
        {
            error = get_if_branch_type(context, statement->ifStmt.elseBranch, &elseType);

            if (error != 0)
            {
                return error;
            }
        }

        if ((thenType != TYPE_NONE && thenType != TYPE_UNIT) || (elseType != TYPE_NONE && elseType != TYPE_UNIT))
        {
            return 6;
        }

        if (thenType == TYPE_NONE || elseType == TYPE_NONE)
        {
            *type = TYPE_NONE;
        }
        else
        {
            *type = TYPE_UNIT;
        }

        return 0;
    }

    if (statement->kind == AST_VAR_DEF || statement->kind == AST_ASSIGN || statement->kind == AST_WHILE ||
        statement->kind == AST_FOR)
    {
        *type = TYPE_UNIT;
        return 0;
    }

    return get_expression_type(context, statement, type);
}

// AI-assisted code
// Prompt: "Pridej odvozeni navratoveho typu funkce, kdyz ho nema
// uvedeny, podle toho co vraci jeji telo"

// infers return type of function without explicit type
static int infer_function_return_type(SemanticContext *context, AstNode *function)
{
    if (context == NULL || function == NULL || function->kind != AST_FN_DEF)
    {
        return 99;
    }

    // explicit return type does not need inference
    if (function->fnDef.retType != NULL)
    {
        return 0;
    }

    if (function->fnDef.body == NULL)
    {
        return 6;
    }

    DataType resultType = TYPE_NONE;

    if (function->fnDef.body->kind == AST_BLOCK)
    {
        AstNode *body = function->fnDef.body;

        if (body->block.stmts.count == 0)
        {
            resultType = TYPE_UNIT;
        }
        else
        {
            AstNode *lastStatement = body->block.stmts.items[body->block.stmts.count - 1];

            // these statements produce unit
            if (lastStatement->kind == AST_VAR_DEF || lastStatement->kind == AST_ASSIGN ||
                lastStatement->kind == AST_WHILE || lastStatement->kind == AST_FOR)
            {
                resultType = TYPE_UNIT;
            }

            // AI-assisted code
            // Prompt: "Uprav zjistovani navratoveho typu funkce tak, aby fungovalo
            // i kdyz je poslednim prikazem if"

            else if (lastStatement->kind == AST_IF)
            {
                int error = 0;

                if (lastStatement->ifStmt.elseBranch != NULL)
                {
                    error = get_if_expression_type(context, lastStatement, &resultType);
                }
                else
                {
                    error = get_if_branch_type(context, lastStatement, &resultType);
                }

                if (error != 0)
                {
                    return error;
                }
            }

            else
            {
                int error = get_expression_type(context, lastStatement, &resultType);

                if (error != 0)
                {
                    return error;
                }
            }
        }
    }
    else
    {
        // one-line function body
        int error = check_expression_identifiers(context, function->fnDef.body);

        if (error != 0)
        {
            return error;
        }

        error = get_expression_type(context, function->fnDef.body, &resultType);

        if (error != 0)
        {
            return error;
        }
    }

    // unresolved type will be handled later
    if (resultType == TYPE_NONE)
    {
        return 0;
    }

    SymtableMember *member = symtable_get_member(context->global, function->fnDef.name);

    if (member == NULL || member->dataType != TYPE_FUNC)
    {
        return 99;
    }

    member->func.returnType = resultType;
    member->func.expectedReturnType = resultType;

    return 0;
}

// AI-assisted code
// Prompt: "Pridej do semantiky pro kazdou funkci vlastni tabulku promennych
// a uloz do ni jeji parametry tak, aby se nedaly menit"

// adds function parameter to the local symbol table
static int add_parameter(Symtable **table, AstNode *parameter)
{
    // check if parameter node is valid
    if (parameter == NULL || parameter->kind != AST_PARAM || parameter->param.type == NULL ||
        parameter->param.type->kind != AST_TYPE)
    {
        return 99;
    }

    // create new local symbol
    SymtableMember member = {0};

    member.id = parameter->param.name;
    member.dataType = parameter->param.type->type.base;
    member.var.expectedDataType = parameter->param.type->type.base;

    // function parameters cannot be modified
    member.var.isModifiable = false;

    // add parameter to the local table
    const int error = symtable_add_member(table, member);
    if (error != 0)
    {
        return error;
    }

    return 0;
}

// AI-assisted code
// Prompt: "Pridej podporu pro funkce predavane jako parametry,
// aby se ulozil jejich typ a daly se potom volat"

// saves complete function types for higher-order parameters
static int add_checked_parameter(SemanticContext *context, Symtable **table, AstNode *parameter)
{
    int error = add_parameter(table, parameter);

    if (error != 0)
    {
        return error;
    }

    context->scopes->head->data = *table;

    if (parameter->param.type->type.base == TYPE_FUNC)
    {
        return save_local_function_type(context, parameter->param.name, parameter->param.type);
    }

    return 0;
}

// AI-assisted code
// Prompt: "Pridej do semantiky podporu pro val a var, aby se ukladaly do tabulky
// promennych a neslo vytvorit dve promenne se stejnym nazvem"

// adds val or var definition to the local symbol table
static int add_variable_definition(Symtable **table, AstNode *varDef)
{
    // check if variable node is valid
    if (varDef == NULL || varDef->kind != AST_VAR_DEF)
    {
        return 99;
    }

    // check explicit type node
    if (varDef->varDef.type != NULL && varDef->varDef.type->kind != AST_TYPE)
    {
        return 99;
    }

    // unknown type is used when type was not specified
    DataType type = TYPE_NONE;

    // use explicit type if it exists
    if (varDef->varDef.type != NULL)
    {
        type = varDef->varDef.type->type.base;
    }

    // create new local symbol
    SymtableMember member = {0};

    member.id = varDef->varDef.name;
    member.dataType = type;
    member.var.expectedDataType = type;

    // var can be changed and val cannot
    member.var.isModifiable = varDef->varDef.isVar;

    // add variable to the local table
    const int error = symtable_add_member(table, member);
    if (error != 0)
    {
        return error;
    }

    return 0;
}

// AI-assisted code
// Prompt: "Pridej druhy pruchod semantiky, ktery znovu zkusi zjistit
// navratove typy funkci, kdyz zavisi na funkcich definovanych pozdeji."

// resolves return types that depend on functions defined later
static int resolve_pending_return_types(SemanticContext *context)
{
    bool changed = true;

    while (changed)
    {
        changed = false;

        for (size_t i = 0; i < context->program->program.fns.count; i++)
        {
            AstNode *function = context->program->program.fns.items[i];

            // explicit return type does not need inference
            if (function->fnDef.retType != NULL)
            {
                continue;
            }

            SymtableMember *member = symtable_get_member(context->global, function->fnDef.name);

            if (member == NULL || member->dataType != TYPE_FUNC)
            {
                return 99;
            }

            // return type is already known
            if (member->func.returnType != TYPE_NONE)
            {
                continue;
            }

            DataType oldType = member->func.returnType;
            int error = 0;

            context->currentFunction = function;

            if (function->fnDef.body != NULL && function->fnDef.body->kind == AST_BLOCK)
            {
                // use the already created function scope
                if (function->fnDef.body->block.localSymtable == NULL)
                {
                    continue;
                }

                list_prepend(&context->scopes, function->fnDef.body->block.localSymtable);

                error = infer_function_return_type(context, function);

                ListEntry *entry;
                list_delete_first(&context->scopes, &entry);
            }
            else
            {
                // create temporary scope for one-line function parameters
                Symtable *localTable = symtable_new();

                list_prepend(&context->scopes, localTable);

                for (size_t j = 0; j < function->fnDef.params.count; j++)
                {
                    error = add_checked_parameter(context, &localTable, function->fnDef.params.items[j]);

                    context->scopes->head->data = localTable;

                    if (error != 0)
                    {
                        break;
                    }
                }

                if (error == 0)
                {
                    error = infer_function_return_type(context, function);
                }

                ListEntry *entry;
                list_delete_first(&context->scopes, &entry);
                free_temporary_scope(context, localTable);
            }

            if (error != 0)
            {
                return error;
            }

            if (oldType == TYPE_NONE && member->func.returnType != TYPE_NONE)
            {
                changed = true;
            }
        }
    }

    context->currentFunction = NULL;

    return 0;
}

static int process_nested_block(SemanticContext *context, AstNode *block);
static int check_for_statement(SemanticContext *context, AstNode *statement);
static int process_if_branch(SemanticContext *context, AstNode *body);

// AI-assisted code
// Prompt: "Pridej do semantiky podporu pro vnorene bloky v if a while,
// aby mely vlastni tabulku promennych a promenne nebyly videt mimo blok."

// processes statements inside one block
static int process_block_statements(SemanticContext *context, AstNode *block, Symtable **localTable)
{
    if (block == NULL || block->kind != AST_BLOCK)
    {
        return 99;
    }

    // go through statements in source order
    for (size_t i = 0; i < block->block.stmts.count; i++)
    {
        AstNode *statement = block->block.stmts.items[i];

        // variable definition
        if (statement->kind == AST_VAR_DEF)
        {

            // AI-assisted code
            // Prompt: "Uprav kontrolu definice promenne tak, aby se nejdrive
            // zkontrolovala jeji pocatecni hodnota a az potom se pridala do tabulky"

            // check initializer before adding the variable
            if (statement->varDef.init != NULL)
            {
                int error = 0;

                // AI-assisted code
                // Prompt: "Uprav kontrolu definice promenne tak, aby se pri ulozeni
                // funkce nebo lambdy overilo, jestli odpovida jejimu typu"

                if (statement->varDef.type != NULL && statement->varDef.type->type.base == TYPE_FUNC)
                {
                    error = check_function_value(context, statement->varDef.init, statement->varDef.type);

                    if (error == 5)
                    {
                        error = 6;
                    }
                }
                else
                {
                    error = check_expression_identifiers(context, statement->varDef.init);
                }

                if (error != 0)
                {
                    return error;
                }
            }

            // AI-assisted code
            // Prompt: "Pridej kontrolu typu pri vytvareni val a var, aby se overilo,
            // ze hodnota odpovida typu promenne, a pokud typ chybi, tak ho zjisti"

            // get initializer type
            DataType initType = TYPE_NONE;

            if (statement->varDef.init != NULL)
            {
                int error = 0;

                // compare a lambda with its declared function type
                if (statement->varDef.init->kind == AST_ID && statement->varDef.type != NULL &&
                    statement->varDef.type->type.base == TYPE_FUNC)
                {
                    initType = TYPE_FUNC;
                }
                else if (statement->varDef.init->kind == AST_LAMBDA && statement->varDef.type != NULL &&
                         statement->varDef.type->type.base == TYPE_FUNC)
                {
                    DataType lambdaResult = TYPE_NONE;
                    error =
                        check_lambda_expression(context, statement->varDef.init, statement->varDef.type, &lambdaResult);
                    initType = TYPE_FUNC;
                }
                else
                {
                    error = get_expression_type(context, statement->varDef.init, &initType);
                }

                if (error != 0)
                {
                    return error;
                }
            }

            // check explicitly specified type
            if (statement->varDef.type != NULL && initType != TYPE_NONE &&
                !types_compatible(statement->varDef.type->type.base, initType))
            {
                return 6;
            }

            // add variable only after checking its initializer
            int error = add_variable_definition(localTable, statement);

            context->scopes->head->data = *localTable;

            if (error != 0)
            {
                return error;
            }

            // infer type if it was not specified
            if (statement->varDef.type == NULL && initType != TYPE_NONE)
            {
                SymtableMember *member = symtable_get_member(*localTable, statement->varDef.name);

                if (member == NULL)
                {
                    return 99;
                }

                member->dataType = initType;
                member->var.expectedDataType = initType;
            }

            // AI-assisted code
            // Prompt: "Uprav semantiku tak, aby se pri ulozeni lambda funkce
            // do promenne zjistil a ulozil jeji typ"

            // save function type for later calls
            if (initType == TYPE_FUNC)
            {
                AstNode *functionType = statement->varDef.type;

                if (functionType == NULL && statement->varDef.init != NULL &&
                    statement->varDef.init->kind == AST_LAMBDA)
                {
                    int error = infer_lambda_full_type(context, statement->varDef.init, &functionType);

                    if (error != 0)
                    {
                        return error;
                    }
                }

                if (functionType == NULL)
                {
                    functionType = infer_function_value_type(context, statement->varDef.init);
                }

                if (functionType == NULL)
                {
                    return 6;
                }

                int error = save_local_function_type(context, statement->varDef.name, functionType);

                if (error != 0)
                {
                    return error;
                }
            }
        }

        // assignment
        else if (statement->kind == AST_ASSIGN)
        {
            int error = check_assignment(context, statement);

            if (error != 0)
            {
                return error;
            }
        }

        // return statement
        else if (statement->kind == AST_RETURN)
        {
            int error = check_return(context, statement);

            if (error != 0)
            {
                return error;
            }
        }

        // AI-assisted code
        // Prompt: "Uprav semantiku tak, aby se kontrolovaly i samostatne
        // vyrazy, i kdyz se jejich vysledek nikam neuklada"

        // standalone expression
        else if (statement->kind == AST_ID || statement->kind == AST_BINARY || statement->kind == AST_UNARY ||
                 statement->kind == AST_CALL || statement->kind == AST_LAMBDA)
        {
            int error = check_expression_identifiers(context, statement);

            if (error != 0)
            {
                return error;
            }

            // check the type even if the value is not used
            DataType expressionType = TYPE_NONE;

            error = get_expression_type(context, statement, &expressionType);

            if (error != 0)
            {
                return error;
            }
        }

        // if statement
        else if (statement->kind == AST_IF)
        {
            // check variables used in condition
            int error = check_expression_identifiers(context, statement->ifStmt.cond);

            if (error != 0)
            {
                return error;
            }

            // AI-assisted code
            // Prompt: "Pridej kontrolu, aby podminka if musela byt boolean,
            // jinak vrat chybu 6"

            // condition must have boolean type
            DataType conditionType = TYPE_NONE;

            error = get_expression_type(context, statement->ifStmt.cond, &conditionType);

            if (error != 0)
            {
                return error;
            }

            if (conditionType != TYPE_BOOLEAN)
            {
                return 6;
            }

            // then branch has its own scope
            if (statement->ifStmt.thenBranch != NULL)
            {
                error = process_if_branch(context, statement->ifStmt.thenBranch);

                if (error != 0)
                {
                    return error;
                }
            }

            // AI-assisted code
            // Prompt: "Uprav semantiku tak, aby kontrolovala i vice vetvi else if
            // a overovala jejich podminky a promenne"

            // check all else if branches
            AstNode *elseBranch = statement->ifStmt.elseBranch;

            while (elseBranch != NULL && elseBranch->kind == AST_IF)
            {
                error = check_expression_identifiers(context, elseBranch->ifStmt.cond);

                if (error != 0)
                {
                    return error;
                }

                DataType elseConditionType = TYPE_NONE;

                error = get_expression_type(context, elseBranch->ifStmt.cond, &elseConditionType);

                if (error != 0)
                {
                    return error;
                }

                if (elseConditionType != TYPE_BOOLEAN)
                {
                    return 6;
                }

                if (elseBranch->ifStmt.thenBranch != NULL)
                {
                    error = process_if_branch(context, elseBranch->ifStmt.thenBranch);

                    if (error != 0)
                    {
                        return error;
                    }
                }

                elseBranch = elseBranch->ifStmt.elseBranch;
            }

            // final else branch has its own scope
            if (elseBranch != NULL)
            {
                error = process_if_branch(context, elseBranch);

                if (error != 0)
                {
                    return error;
                }
            }
        }

        // for statement
        else if (statement->kind == AST_FOR)
        {
            int error = check_for_statement(context, statement);

            if (error != 0)
            {
                return error;
            }
        }

        // while statement
        else if (statement->kind == AST_WHILE)
        {
            // check variables used in condition
            int error = check_expression_identifiers(context, statement->whileStmt.cond);

            if (error != 0)
            {
                return error;
            }

            // AI-assisted code
            // Prompt: "Pridej kontrolu, aby podminka if musela byt boolean,
            // jinak vrat chybu 6"

            // condition must have boolean type
            DataType conditionType = TYPE_NONE;

            error = get_expression_type(context, statement->whileStmt.cond, &conditionType);

            if (error != 0)
            {
                return error;
            }

            if (conditionType != TYPE_BOOLEAN)
            {
                return 6;
            }

            // AI-assisted code
            // Prompt: "Uprav kontrolu while tak, aby fungovalo i jednoradkove telo
            // a promenne uvnitr mely vlastni scope"

            // while body has its own scope, including one-line bodies
            if (statement->whileStmt.body == NULL)
            {
                return 99;
            }

            error = process_if_branch(context, statement->whileStmt.body);

            if (error != 0)
            {
                return error;
            }
        }
    }

    return 0;
}

// AI-assisted code
// Prompt: "Pridej do semantiky podporu pro vnorene bloky v if a while,
// aby mely vlastni tabulku promennych a promenne nebyly videt mimo blok"

// creates and processes one nested scope
static int process_nested_block(SemanticContext *context, AstNode *block)
{
    if (block == NULL || block->kind != AST_BLOCK)
    {
        return 99;
    }

    // create table for the new scope
    Symtable *localTable = symtable_new();

    // new scope becomes the innermost scope
    list_prepend(&context->scopes, localTable);

    // process statements inside the new scope
    int error = process_block_statements(context, block, &localTable);

    if (error != 0)
    {
        ListEntry *entry;
        list_delete_first(&context->scopes, &entry);
        free_temporary_scope(context, localTable);
        return error;
    }

    // keep table in the ast block
    block->block.localSymtable = localTable;

    // leave the scope
    ListEntry *entry;
    list_delete_first(&context->scopes, &entry);

    return 0;
}

// AI-assisted code
// Prompt: "Pridej do semantiky kontrolu cyklu for, aby se overily
// jeho hodnoty, podminky a promenna pouzita v cyklu"

// checks for loop bounds, guards and the control variable
static int check_for_statement(SemanticContext *context, AstNode *statement)
{
    if (statement == NULL || statement->kind != AST_FOR || statement->forStmt.body == NULL)
    {
        return 99;
    }

    AstNode *bounds[] = {statement->forStmt.from, statement->forStmt.to, statement->forStmt.step};

    // bounds and step are evaluated before defining the control variable
    for (size_t i = 0; i < 3; i++)
    {
        if (bounds[i] == NULL)
        {
            if (i == 2)
            {
                continue;
            }

            return 99;
        }

        int error = check_expression_identifiers(context, bounds[i]);

        if (error != 0)
        {
            return error;
        }

        DataType type = TYPE_NONE;
        error = get_expression_type(context, bounds[i], &type);

        if (error != 0)
        {
            return error;
        }

        if (type != TYPE_INT)
        {
            return 6;
        }
    }

    // AI-assisted code
    // Prompt: "Uprav kontrolu cyklu for tak, aby se nesmel pouzit
    // nulovy krok a vratila se semanticka chyba"

    // zero literal step is not allowed
    if (statement->forStmt.step != NULL && statement->forStmt.step->kind == AST_INT_LIT &&
        statement->forStmt.step->intLit.value == 0)
    {
        return 10;
    }

    Symtable *localTable = symtable_new();
    list_prepend(&context->scopes, localTable);

    // the control variable is a new immutable Int
    SymtableMember member = {0};
    member.id = statement->forStmt.var;
    member.dataType = TYPE_INT;
    member.var.expectedDataType = TYPE_INT;
    member.var.isModifiable = false;
    context->scopes->head->data = localTable;
    int error = symtable_add_member(&localTable, member);

    if (error != 0)
    {
        return error;
    }

    // int error = 0;

    for (size_t i = 0; i < statement->forStmt.guards.count; i++)
    {
        AstNode *guard = statement->forStmt.guards.items[i];
        error = check_expression_identifiers(context, guard);

        if (error != 0)
        {
            break;
        }

        DataType type = TYPE_NONE;
        error = get_expression_type(context, guard, &type);

        if (error != 0)
        {
            break;
        }

        if (type != TYPE_BOOLEAN)
        {
            error = 6;
            break;
        }
    }

    // AI-assisted code
    // Prompt: "Uprav kontrolu cyklu for tak, aby fungoval i bez slozenych
    // zavorek a jeho telo se spravne zkontrolovalo"

    // a one-line loop body is checked like one statement in a block
    AstNode *body = statement->forStmt.body;
    AstNode *checkBlock = body;

    if (body->kind != AST_BLOCK)
    {
        checkBlock = ast_block(body->line);
        ast_list_push(&checkBlock->block.stmts, body);
        statement->forStmt.localSymtable = localTable;
    }

    if (error == 0)
    {
        error = process_block_statements(context, checkBlock, &localTable);
    }

    if (error == 0 && body->kind == AST_BLOCK)
    {
        body->block.localSymtable = localTable;
    }

    ListEntry *entry;
    list_delete_first(&context->scopes, &entry);

    if (error != 0)
    {
        free_temporary_scope(context, localTable);
    }

    return error;
}

// AI-assisted code
// Prompt: "Pridej do semantiky podporu pro if jako vyraz,
// aby se kontrolovaly typy obou vetvi a jejich vysledek"

// checks one branch of if, including one-line statements
static int process_if_branch(SemanticContext *context, AstNode *body)
{
    if (body == NULL)
    {
        return 99;
    }

    if (body->kind == AST_BLOCK)
    {
        if (body->block.localSymtable != NULL)
        {
            return 0;
        }

        return process_nested_block(context, body);
    }

    Symtable *localTable = symtable_new();

    if (localTable == NULL)
    {
        return 99;
    }

    AstNode *checkBlock = ast_block(body->line);
    ast_list_push(&checkBlock->block.stmts, body);
    list_prepend(&context->scopes, localTable);

    int error = process_block_statements(context, checkBlock, &localTable);

    ListEntry *entry;
    list_delete_first(&context->scopes, &entry);
    free_temporary_scope(context, localTable);
    return error;
}

// AI-assisted code
// Prompt: "Pridej do semantiky podporu pro if jako vyraz,
// aby se kontrolovaly typy obou vetvi a jejich vysledek"

// gets the type returned by one branch of an if expression
static int get_if_value_branch_type(SemanticContext *context, AstNode *branch, DataType *type)
{
    if (branch == NULL)
    {
        return 6;
    }

    if (branch->kind == AST_BLOCK)
    {
        int error = process_if_branch(context, branch);

        if (error != 0)
        {
            return error;
        }

        if (branch->block.stmts.count == 0)
        {
            return 99;
        }

        list_prepend(&context->scopes, branch->block.localSymtable);
        AstNode *last = branch->block.stmts.items[branch->block.stmts.count - 1];

        if (last->kind == AST_VAR_DEF || last->kind == AST_ASSIGN || last->kind == AST_WHILE || last->kind == AST_FOR)
        {
            *type = TYPE_UNIT;
            error = 0;
        }
        else
        {
            error = get_if_value_branch_type(context, last, type);
        }

        ListEntry *entry;
        list_delete_first(&context->scopes, &entry);
        return error;
    }

    if (branch->kind == AST_IF)
    {
        return get_if_expression_type(context, branch, type);
    }

    if (branch->kind == AST_ASSIGN || branch->kind == AST_WHILE || branch->kind == AST_FOR)
    {
        int error = process_if_branch(context, branch);

        if (error != 0)
        {
            return error;
        }

        *type = TYPE_UNIT;
        return 0;
    }

    if (branch->kind == AST_RETURN || branch->kind == AST_VAR_DEF)
    {
        return 6;
    }

    int error = check_expression_identifiers(context, branch);

    if (error != 0)
    {
        return error;
    }

    return get_expression_type(context, branch, type);
}

// AI-assisted code
// Prompt: "Pridej do semantiky podporu pro if jako vyraz,
// aby se kontrolovaly typy obou vetvi a jejich vysledek"

// checks if used as an expression and gets its result type
static int get_if_expression_type(SemanticContext *context, AstNode *statement, DataType *type)
{
    if (statement == NULL || statement->kind != AST_IF || statement->ifStmt.elseBranch == NULL)
    {
        return 6;
    }

    int error = check_expression_identifiers(context, statement->ifStmt.cond);

    if (error != 0)
    {
        return error;
    }

    DataType conditionType = TYPE_NONE;
    error = get_expression_type(context, statement->ifStmt.cond, &conditionType);

    if (error != 0)
    {
        return error;
    }

    if (conditionType != TYPE_BOOLEAN)
    {
        return 6;
    }

    DataType thenType = TYPE_NONE;
    DataType elseType = TYPE_NONE;

    error = get_if_value_branch_type(context, statement->ifStmt.thenBranch, &thenType);

    if (error != 0)
    {
        return error;
    }

    error = get_if_value_branch_type(context, statement->ifStmt.elseBranch, &elseType);

    if (error != 0)
    {
        return error;
    }

    if (thenType == TYPE_NONE || elseType == TYPE_NONE)
    {
        return 6;
    }

    if (thenType == elseType)
    {
        *type = thenType;
        return 0;
    }

    if ((thenType == TYPE_INT && elseType == TYPE_DOUBLE) || (thenType == TYPE_DOUBLE && elseType == TYPE_INT))
    {
        *type = TYPE_DOUBLE;
        return 0;
    }

    return 6;
}

// AI-assisted code
// Prompt: "Pridej funkci pro porovnani dvou typu, aby se kontrolovaly
// i typy parametru a navratove hodnoty u funkci"

// compares declared types, including nested function types
static bool same_ast_type(AstNode *first, AstNode *second)
{
    if (first == NULL || second == NULL || first->kind != AST_TYPE || second->kind != AST_TYPE)
    {
        return false;
    }

    if (first->type.base != second->type.base)
    {
        return false;
    }

    if (first->type.base != TYPE_FUNC)
    {
        return true;
    }

    if (first->type.params.count != second->type.params.count)
    {
        return false;
    }

    for (size_t i = 0; i < first->type.params.count; i++)
    {
        if (!same_ast_type(first->type.params.items[i], second->type.params.items[i]))
        {
            return false;
        }
    }

    return same_ast_type(first->type.ret, second->type.ret);
}

// AI-assisted code
// Prompt: "Pridej do semantiky kontrolu lambda funkci, jejich parametru
// a navratovych typu, aby nemohly pouzivat promenne zvenku ani return"

// checks lambda parameters, body and optional declared function type
static int check_lambda_expression(SemanticContext *context, AstNode *lambda, AstNode *expectedType, DataType *bodyType)
{
    if (lambda == NULL || lambda->kind != AST_LAMBDA || lambda->lambda.body == NULL || bodyType == NULL)
    {
        return 99;
    }

    if (expectedType != NULL)
    {
        if (expectedType->kind != AST_TYPE || expectedType->type.base != TYPE_FUNC || expectedType->type.ret == NULL)
        {
            return 99;
        }

        if (lambda->lambda.params.count != expectedType->type.params.count)
        {
            return 6;
        }

        for (size_t i = 0; i < lambda->lambda.params.count; i++)
        {
            AstNode *param = lambda->lambda.params.items[i];

            if (param == NULL || param->kind != AST_PARAM ||
                !same_ast_type(param->param.type, expectedType->type.params.items[i]))
            {
                return 6;
            }
        }
    }

    // lambda cannot access local variables from the outer function
    LinkedList *outerScopes = context->scopes;
    bool wasInsideLambda = context->insideLambda;
    context->scopes = list_create_empty();
    context->insideLambda = true;

    AstNode *body = lambda->lambda.body;
    bool savedTable = body->kind == AST_BLOCK && body->block.localSymtable != NULL;
    Symtable *localTable = NULL;

    if (savedTable)
    {
        localTable = body->block.localSymtable;
    }
    else
    {
        localTable = symtable_new();
    }

    list_prepend(&context->scopes, localTable);
    int error = 0;

    if (!savedTable)
    {
        for (size_t i = 0; i < lambda->lambda.params.count; i++)
        {
            error = add_checked_parameter(context, &localTable, lambda->lambda.params.items[i]);
            context->scopes->head->data = localTable;

            if (error != 0)
            {
                break;
            }
        }
    }

    if (error == 0 && body->kind == AST_BLOCK)
    {
        if (!savedTable)
        {
            error = process_block_statements(context, body, &localTable);
        }

        if (error == 0)
        {
            if (body->block.stmts.count == 0)
            {
                *bodyType = TYPE_UNIT;
            }
            else
            {
                AstNode *last = body->block.stmts.items[body->block.stmts.count - 1];

                if (last->kind == AST_VAR_DEF || last->kind == AST_ASSIGN || last->kind == AST_WHILE ||
                    last->kind == AST_FOR)
                {
                    *bodyType = TYPE_UNIT;
                }
                else if (last->kind == AST_IF && last->ifStmt.elseBranch == NULL)
                {
                    *bodyType = TYPE_UNIT;
                }
                else
                {
                    error = get_expression_type(context, last, bodyType);
                }
            }
        }
    }
    else if (error == 0)
    {
        error = check_expression_identifiers(context, body);

        if (error == 0)
        {
            error = get_expression_type(context, body, bodyType);
        }
    }

    // check the full function type when lambda returns a function
    if (error == 0 && expectedType != NULL)
    {
        AstNode *resultType = expectedType->type.ret;

        if (resultType->type.base == TYPE_FUNC)
        {
            AstNode *result = body;

            if (body->kind == AST_BLOCK)
            {
                if (body->block.stmts.count == 0)
                {
                    error = 6;
                }
                else
                {
                    result = body->block.stmts.items[body->block.stmts.count - 1];
                }
            }

            if (error == 0)
            {
                error = check_function_value(context, result, resultType);

                if (error == 5)
                {
                    error = 6;
                }
            }
        }
        else if (!types_compatible(resultType->type.base, *bodyType))
        {
            error = 6;
        }
    }

    ListEntry *entry;
    list_delete_first(&context->scopes, &entry);
    list_delete_all(&context->scopes);
    context->scopes = outerScopes;
    context->insideLambda = wasInsideLambda;

    if (!savedTable)
    {
        if (error == 0 && body->kind == AST_BLOCK)
        {
            body->block.localSymtable = localTable;
        }
        else
        {
            free_temporary_scope(context, localTable);
        }
    }

    return error;
}

// AI-assisted code
// Prompt: "Pridej odvozovani typu lambda funkci podle jejich parametru
// a toho co vraci, vcetne lambd uvnitr dalsich lambd"

// infers a complete type, including lambdas returned by another lambda
static int infer_lambda_full_type(SemanticContext *context, AstNode *lambda, AstNode **fullType)
{
    if (lambda == NULL || lambda->kind != AST_LAMBDA || fullType == NULL)
    {
        return 99;
    }

    DataType bodyType = TYPE_NONE;
    int error = check_lambda_expression(context, lambda, NULL, &bodyType);

    if (error != 0)
    {
        return error;
    }

    AstNode *type = ast_type(TYPE_FUNC, lambda->line);

    for (size_t i = 0; i < lambda->lambda.params.count; i++)
    {
        AstNode *param = lambda->lambda.params.items[i];
        ast_list_push(&type->type.params, param->param.type);
    }

    if (bodyType != TYPE_FUNC)
    {
        if (bodyType == TYPE_NONE)
        {
            return 6;
        }

        type->type.ret = ast_type(bodyType, lambda->line);
        *fullType = type;
        return 0;
    }

    AstNode *last = lambda->lambda.body;

    if (last->kind == AST_BLOCK)
    {
        if (last->block.stmts.count == 0)
        {
            return 6;
        }

        last = last->block.stmts.items[last->block.stmts.count - 1];
    }

    if (last->kind == AST_LAMBDA)
    {
        error = infer_lambda_full_type(context, last, &type->type.ret);

        if (error != 0)
        {
            return error;
        }
    }
    else if (last->kind == AST_ID || last->kind == AST_CALL)
    {
        AstNode *resultType = NULL;
        char *name = NULL;

        if (last->kind == AST_ID)
        {
            name = last->id.name;
        }
        else
        {
            name = last->call.name;
        }

        // check function parameters in a one-line lambda body
        for (size_t i = 0; i < lambda->lambda.params.count; i++)
        {
            AstNode *param = lambda->lambda.params.items[i];

            if (strcmp(param->param.name, name) == 0 && param->param.type->type.base == TYPE_FUNC)
            {
                if (last->kind == AST_ID)
                {
                    resultType = param->param.type;
                }
                else
                {
                    resultType = param->param.type->type.ret;
                }

                break;
            }
        }

        bool pushedScope = false;

        if (resultType == NULL && lambda->lambda.body->kind == AST_BLOCK &&
            lambda->lambda.body->block.localSymtable != NULL)
        {
            list_prepend(&context->scopes, lambda->lambda.body->block.localSymtable);
            pushedScope = true;
        }

        if (resultType == NULL)
        {
            resultType = infer_function_value_type(context, last);
        }

        if (pushedScope)
        {
            ListEntry *entry;
            list_delete_first(&context->scopes, &entry);
        }

        if (resultType == NULL || resultType->kind != AST_TYPE || resultType->type.base != TYPE_FUNC ||
            resultType->type.ret == NULL)
        {
            return 6;
        }

        type->type.ret = resultType;
    }
    else
    {
        return 6;
    }

    *fullType = type;
    return 0;
}

// AI-assisted code
// Prompt: "Pridej kontrolu, aby if mohl vracet funkci
// a aby vysledek odpovidal ocekavanemu typu"

// checks a function value returned by one if branch
static int check_function_value_if_branch(SemanticContext *context, AstNode *branch, AstNode *expectedType)
{
    if (branch == NULL)
    {
        return 5;
    }

    if (branch->kind != AST_BLOCK)
    {
        return check_function_value(context, branch, expectedType);
    }

    int error = process_if_branch(context, branch);

    if (error != 0)
    {
        return error;
    }

    if (branch->block.stmts.count == 0 || branch->block.localSymtable == NULL)
    {
        return 5;
    }

    list_prepend(&context->scopes, branch->block.localSymtable);

    AstNode *last = branch->block.stmts.items[branch->block.stmts.count - 1];
    error = check_function_value(context, last, expectedType);

    ListEntry *entry;
    list_delete_first(&context->scopes, &entry);

    return error;
}

// AI-assisted code
// Prompt: "Pridej kontrolu pri predavani funkci jako argumentu,
// aby sedely typy jejich parametru a navratova hodnota"

// checks a function value against its complete declared type
static int check_function_value(SemanticContext *context, AstNode *expression, AstNode *expectedType)
{
    if (expression == NULL || expectedType == NULL || expectedType->kind != AST_TYPE ||
        expectedType->type.base != TYPE_FUNC || expectedType->type.ret == NULL)
    {
        return 99;
    }

    if (expression->kind == AST_LAMBDA)
    {
        DataType bodyType = TYPE_NONE;
        return check_lambda_expression(context, expression, expectedType, &bodyType);
    }

    if (expression->kind == AST_IF)
    {
        if (expression->ifStmt.elseBranch == NULL)
        {
            return 5;
        }

        int error = check_expression_identifiers(context, expression->ifStmt.cond);

        if (error != 0)
        {
            return error;
        }

        DataType conditionType = TYPE_NONE;
        error = get_expression_type(context, expression->ifStmt.cond, &conditionType);

        if (error != 0)
        {
            return error;
        }

        if (conditionType != TYPE_BOOLEAN)
        {
            return 6;
        }

        error = check_function_value_if_branch(context, expression->ifStmt.thenBranch, expectedType);

        if (error != 0)
        {
            return error;
        }

        return check_function_value_if_branch(context, expression->ifStmt.elseBranch, expectedType);
    }

    // AI-assisted code
    // Prompt: "Uprav zjistovani typu vyrazu tak, aby se spravne urcil
    // navratovy typ i pri volani funkce ulozene v promenne"

    if (expression->kind == AST_CALL)
    {
        int error = check_function_call(context, expression);

        if (error != 0)
        {
            return error;
        }

        AstNode *actualType = NULL;
        SymtableMember *local = find_variable(context, expression->call.name);

        if (local != NULL)
        {
            AstNode *calleeType = find_local_function_type(context, local);

            if (calleeType != NULL)
            {
                actualType = calleeType->type.ret;
            }
        }
        else
        {
            AstNode *function = find_user_function(context, expression->call.name);

            if (function != NULL)
            {
                actualType = function->fnDef.retType;
            }
        }

        if (actualType == NULL || !same_ast_type(actualType, expectedType))
        {
            return 5;
        }

        return 0;
    }

    if (expression->kind != AST_ID)
    {
        return 5;
    }

    SymtableMember *local = find_variable(context, expression->id.name);

    if (local != NULL)
    {
        if (local->dataType != TYPE_FUNC)
        {
            return 5;
        }

        AstNode *actualType = find_local_function_type(context, local);

        if (actualType == NULL || !same_ast_type(actualType, expectedType))
        {
            return 5;
        }

        return 0;
    }

    SymtableMember *global = symtable_get_member(context->global, expression->id.name);

    if (global == NULL || global->dataType != TYPE_FUNC)
    {
        return 3;
    }

    if (global->func.numOfParams != expectedType->type.params.count)
    {
        return 5;
    }

    AstNode *function = find_user_function(context, expression->id.name);

    if (function != NULL)
    {
        for (size_t i = 0; i < function->fnDef.params.count; i++)
        {
            AstNode *param = function->fnDef.params.items[i];

            if (param == NULL || param->kind != AST_PARAM ||
                !same_ast_type(param->param.type, expectedType->type.params.items[i]))
            {
                return 5;
            }
        }

        if (function->fnDef.retType != NULL)
        {
            if (!same_ast_type(function->fnDef.retType, expectedType->type.ret))
            {
                return 5;
            }
        }
        else if (global->func.returnType == TYPE_NONE)
        {
            return 6;
        }
        else if (expectedType->type.ret->type.base != global->func.returnType || global->func.returnType == TYPE_FUNC)
        {
            return 5;
        }

        return 0;
    }

    if (!global->func.isBuiltIn || expectedType->type.ret->type.base != global->func.returnType)
    {
        return 5;
    }

    for (size_t i = 0; i < expectedType->type.params.count; i++)
    {
        AstNode *param = expectedType->type.params.items[i];

        if (param == NULL || param->kind != AST_TYPE || param->type.base != global->func.paramTypes[i])
        {
            return 5;
        }
    }

    return 0;
}

// AI-assisted code
// Prompt: "Pridej kontrolu pri predavani funkci jako argumentu,
// aby sedely typy jejich parametru a navratova hodnota"

// distinguishes a wrong function argument from an invalid lambda body
static int check_function_argument_value(SemanticContext *context, AstNode *argument, AstNode *expectedType)
{
    int error = check_function_value(context, argument, expectedType);

    if (error != 6 || argument == NULL || argument->kind != AST_LAMBDA)
    {
        return error;
    }

    DataType bodyType = TYPE_NONE;
    int bodyError = check_lambda_expression(context, argument, NULL, &bodyType);

    if (bodyError != 0)
    {
        return bodyError;
    }

    return 5;
}

// AI-assisted code
// Prompt: "Uprav semantiku tak, aby se funkce kontrolovaly ve spravnem
// poradi a slo zjistit jejich navratove typy i pri volani jinych funkci"

// finds a function whose called functions already have return types
static int find_ready_function(SemanticContext *context, bool *processed, size_t *index)
{
    size_t count = context->program->program.fns.count;
    bool *visited = calloc(count, sizeof(bool));

    if (visited == NULL)
    {
        return 99;
    }

    for (size_t i = 0; i < count; i++)
    {
        if (processed[i])
        {
            continue;
        }

        AstNode *function = context->program->program.fns.items[i];
        bool ready = true;

        for (size_t j = 0; j < count; j++)
        {
            AstNode *dependency = context->program->program.fns.items[j];

            if (i == j || dependency->fnDef.retType != NULL)
            {
                continue;
            }

            SymtableMember *member = symtable_get_member(context->global, dependency->fnDef.name);

            if (member == NULL)
            {
                free(visited);
                return 99;
            }

            if (member->func.returnType != TYPE_NONE)
            {
                continue;
            }

            memset(visited, 0, count * sizeof(bool));
            visited[i] = true;

            if (reaches_function_body(context, function, dependency->fnDef.name, visited))
            {
                ready = false;
                break;
            }

            if (context->dependencyOOM)
            {
                free(visited);
                return 99;
            }
        }

        if (ready)
        {
            *index = i;
            free(visited);
            return 0;
        }
    }

    free(visited);
    return 6;
}

// AI-assisted code
// Prompt: "Pridej do semantiky pro kazdou funkci vlastni tabulku promennych
// a uloz do ni jeji parametry tak, aby se nedaly menit"

// creates local scopes for functions
static int prepare_function_scopes(SemanticContext *context, AstNode *program)
{
    size_t count = program->program.fns.count;
    bool *processed = calloc(count, sizeof(bool));

    if (processed == NULL)
    {
        return 99;
    }

    // check functions after their inferred return types are known
    for (size_t i = 0; i < count; i++)
    {
        size_t nextIndex = 0;
        int error = find_ready_function(context, processed, &nextIndex);

        if (error != 0)
        {
            free(processed);
            return error;
        }

        AstNode *function = program->program.fns.items[nextIndex];
        processed[nextIndex] = true;

        // function node must be valid
        if (function == NULL || function->kind != AST_FN_DEF)
        {
            free(processed);
            return 99;
        }

        // create local table for this function
        Symtable *localTable = symtable_new();

        // put new scope at the beginning of the scope list
        list_prepend(&context->scopes, localTable);

        // remember which function is currently checked
        context->currentFunction = function;

        // add all function parameters to the local table
        for (size_t j = 0; j < function->fnDef.params.count; j++)
        {
            int error = add_checked_parameter(context, &localTable, function->fnDef.params.items[j]);

            // update table pointer stored in the current scope
            context->scopes->head->data = localTable;

            if (error != 0)
            {
                ListEntry *entry;
                list_delete_first(&context->scopes, &entry);
                free_temporary_scope(context, localTable);
                free(processed);
                return error;
            }
        }

        // block body uses the same scope as function parameters
        if (function->fnDef.body != NULL && function->fnDef.body->kind == AST_BLOCK)
        {
            // process statements in the function body
            int error = process_block_statements(context, function->fnDef.body, &localTable);

            if (error != 0)
            {
                ListEntry *entry;
                list_delete_first(&context->scopes, &entry);
                free_temporary_scope(context, localTable);
                free(processed);
                return error;
            }

            // infer return type if it was not specified
            error = infer_function_return_type(context, function);

            if (error != 0)
            {
                ListEntry *entry;
                list_delete_first(&context->scopes, &entry);
                free_temporary_scope(context, localTable);
                free(processed);
                return error;
            }

            // check implicit function result
            error = check_function_body_result(context, function);

            if (error != 0)
            {
                ListEntry *entry;
                list_delete_first(&context->scopes, &entry);
                free_temporary_scope(context, localTable);
                free(processed);
                return error;
            }

            // keep the local table in the function body
            function->fnDef.body->block.localSymtable = localTable;

            // remove scope from active scopes
            ListEntry *entry;
            list_delete_first(&context->scopes, &entry);
        }
        else
        {
            // infer return type from one-line body
            int error = infer_function_return_type(context, function);

            if (error != 0)
            {
                ListEntry *entry;
                list_delete_first(&context->scopes, &entry);
                free_temporary_scope(context, localTable);
                free(processed);
                return error;
            }

            // AI-assisted code
            // Prompt: "pridej kontrolu navratoveho typu u typovane
            // jednorradkove funkce"

            // check explicit return type of one-line body
            error = check_function_body_result(context, function);

            if (error != 0)
            {
                ListEntry *entry;
                list_delete_first(&context->scopes, &entry);
                free_temporary_scope(context, localTable);
                free(processed);
                return error;
            }

            // body is not a block so the temporary table is not needed
            ListEntry *entry;
            list_delete_first(&context->scopes, &entry);
            function->fnDef.localSymtable = localTable;
        }
    }

    free(processed);

    // no function is active anymore
    context->currentFunction = NULL;

    return 0;
}

// AI-assisted code
// Prompt: "Pridej hlavni funkci semanticke analyzy, ktera postupne
// spusti vsechny kontroly programu a vrati pripadnou chybu"

// starts semantic analysis of the whole program
int semantic_analyze(AstNode *program)
{
    // semantic analysis needs a valid program node
    if (program == NULL || program->kind != AST_PROGRAM)
    {
        fprintf(stderr, "Invalid program AST\n");
        return 99;
    }

    // create global symbol table
    program->program.globalSymtable = symtable_new();

    // add builtin functions first
    int error = add_builtins(&program->program.globalSymtable);

    if (error != 0)
    {
        return error;
    }

    // collect all user functions
    error = collect_functions(program);

    if (error != 0)
    {
        return error;
    }

    // create context for the next semantic checks
    SemanticContext context = {0};

    context.program = program;
    context.global = program->program.globalSymtable;
    context.scopes = list_create_empty();

    // recursive functions must have explicit return type
    error = check_recursive_return_types(&context);

    if (error != 0)
    {
        list_delete_all(&context.scopes);
        return error;
    }

    // prepare local scopes for all functions
    error = prepare_function_scopes(&context, program);

    // resolve return types that could not be inferred in the first pass
    if (error == 0)
    {
        error = resolve_pending_return_types(&context);
    }

    // AI-assisted code
    // Prompt: "Pridej kontrolu, aby funkce main mela vzdy navratovy
    // typ Unit a jinak se vratila semanticka chyba"

    // main must have unit as its final return type
    if (error == 0)
    {
        for (size_t i = 0; i < program->program.fns.count; i++)
        {
            AstNode *function = program->program.fns.items[i];

            if (function->fnDef.isMain)
            {
                SymtableMember *member = symtable_get_member(context.global, function->fnDef.name);

                if (member == NULL)
                {
                    error = 99;
                }
                else if (member->func.returnType != TYPE_UNIT)
                {
                    error = 6;
                }

                break;
            }
        }
    }

    // AI-assisted code
    // Prompt: "Uprav semantic.c tak, aby se po dokonceni semanticke
    // analyzy uvolnily vsechny ulozene typy funkci"

    // free saved function types
    FunctionTypeBinding *binding = context.functionTypes;

    while (binding != NULL)
    {
        FunctionTypeBinding *next = binding->next;
        free(binding);
        binding = next;
    }

    // active scope list is no longer needed
    list_delete_all(&context.scopes);

    return error;
}