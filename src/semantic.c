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
    // builtin with the same name already exists
    if (symtable_get_member(*table, name) != NULL)
    {
        return 4;
    }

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
    symtable_add_member(table, member);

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

// adds one user function to the global symbol table
static int add_user_function(Symtable **table, AstNode *function)
{
    // function with the same name already exists
    if (symtable_get_member(*table, function->fnDef.name) != NULL)
    {
        return 4;
    }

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

    // add function to the global table
    symtable_add_member(table, member);

    return 0;
}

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
} SemanticContext;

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

// checks if function calls target function directly or indirectly
static bool reaches_function(SemanticContext *context, AstNode *node, char *targetName, bool *visited)
{
    if (node == NULL)
    {
        return false;
    }

    if (node->kind == AST_CALL)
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

                if (reaches_function(context, calledFunction->fnDef.body, targetName, visited))
                {
                    return true;
                }
            }
        }

        for (size_t i = 0; i < node->call.args.count; i++)
        {
            if (reaches_function(context, node->call.args.items[i], targetName, visited))
            {
                return true;
            }
        }

        return false;
    }

    if (node->kind == AST_BLOCK)
    {
        for (size_t i = 0; i < node->block.stmts.count; i++)
        {
            if (reaches_function(context, node->block.stmts.items[i], targetName, visited))
            {
                return true;
            }
        }

        return false;
    }

    if (node->kind == AST_VAR_DEF)
    {
        return reaches_function(context, node->varDef.init, targetName, visited);
    }

    if (node->kind == AST_ASSIGN)
    {
        return reaches_function(context, node->assign.value, targetName, visited);
    }

    if (node->kind == AST_RETURN)
    {
        return reaches_function(context, node->ret.value, targetName, visited);
    }

    if (node->kind == AST_IF)
    {
        if (reaches_function(context, node->ifStmt.cond, targetName, visited))
        {
            return true;
        }

        if (reaches_function(context, node->ifStmt.thenBranch, targetName, visited))
        {
            return true;
        }

        return reaches_function(context, node->ifStmt.elseBranch, targetName, visited);
    }

    if (node->kind == AST_WHILE)
    {
        if (reaches_function(context, node->whileStmt.cond, targetName, visited))
        {
            return true;
        }

        return reaches_function(context, node->whileStmt.body, targetName, visited);
    }

    if (node->kind == AST_BINARY)
    {
        if (reaches_function(context, node->binaryOp.lNode, targetName, visited))
        {
            return true;
        }

        return reaches_function(context, node->binaryOp.rNode, targetName, visited);
    }

    if (node->kind == AST_UNARY)
    {
        return reaches_function(context, node->unaryOp.expr, targetName, visited);
    }

    return false;
}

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

        bool recursive = reaches_function(context, function->fnDef.body, function->fnDef.name, visited);

        free(visited);

        if (recursive)
        {
            return 6;
        }
    }

    return 0;
}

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

// checks function call
static int check_function_call(SemanticContext *context, AstNode *call)
{
    if (call == NULL || call->kind != AST_CALL)
    {
        return 99;
    }

    // function must exist in the global table
    SymtableMember *function = symtable_get_member(context->global, call->call.name);

    if (function == NULL || function->dataType != TYPE_FUNC)
    {
        return 3;
    }

    // number of arguments must match
    if ((int)call->call.args.count != function->func.numOfParams)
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

    // check all arguments
    for (size_t i = 0; i < call->call.args.count; i++)
    {
        AstNode *argument = call->call.args.items[i];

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

        // builtin parameter types are stored in the global table
        if (function->func.isBuiltIn)
        {
            expectedType = function->func.paramTypes[i];
        }
        else
        {
            AstNode *parameter = userFunction->fnDef.params.items[i];

            if (parameter == NULL || parameter->kind != AST_PARAM || parameter->param.type == NULL || parameter->param.type->kind != AST_TYPE)
            {
                return 99;
            }

            expectedType = parameter->param.type->type.base;
        }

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

// checks if type is numeric
static bool is_numeric_type(DataType type)
{
    return type == TYPE_INT || type == TYPE_DOUBLE;
}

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
        SymtableMember *function = symtable_get_member(context->global, expression->call.name);

        if (function == NULL || function->dataType != TYPE_FUNC)
        {
            return 3;
        }

        *type = function->func.returnType;
        return 0;
    }

    if (expression->kind == AST_UNARY)
    {
        DataType exprType = TYPE_NONE;

        int error = get_expression_type(context, expression->unaryOp.expr, &exprType);

        if (error != 0)
        {
            return error;
        }

        // unary plus and minus work only with numbers
        if (expression->unaryOp.operator == PREC_PLUS || expression->unaryOp.operator == PREC_MINUS)
        {
            if (!is_numeric_type(exprType))
            {
                return 6;
            }

            *type = exprType;
            return 0;
        }

        // logical not works only with boolean
        if (expression->unaryOp.operator == PREC_NOT)
        {
            if (exprType != TYPE_BOOLEAN)
            {
                return 6;
            }

            *type = TYPE_BOOLEAN;
            return 0;
        }

        return 99;
    }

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

            return 0;
        }

        // ordered comparison works with numbers or two strings
        if (operator == PREC_LESS || operator == PREC_LESS_EQUAL || operator == PREC_GREATER || operator == PREC_GREATER_EQUAL)
        {
            bool numeric = is_numeric_type(leftType) && is_numeric_type(rightType);
            bool strings = leftType == TYPE_STRING && rightType == TYPE_STRING;

            if (!numeric && !strings)
            {
                return 6;
            }

            *type = TYPE_BOOLEAN;
            return 0;
        }

        // equality works with same types or two numeric types
        if (operator == PREC_EQUAL || operator == PREC_NOT_EQUAL)
        {
            bool sameType = leftType == rightType;
            bool numeric = is_numeric_type(leftType) && is_numeric_type(rightType);

            if (!sameType && !numeric)
            {
                return 6;
            }

            *type = TYPE_BOOLEAN;
            return 0;
        }

        // logical operators require boolean values
        if (operator == PREC_AND || operator == PREC_OR)
        {
            if (leftType != TYPE_BOOLEAN || rightType != TYPE_BOOLEAN)
            {
                return 6;
            }

            *type = TYPE_BOOLEAN;
            return 0;
        }

        return 99;
    }

    *type = TYPE_NONE;

    return 0;
}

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

    // check variables used on the right side
    int error = check_expression_identifiers(context, assignment->assign.value);

    if (error != 0)
    {
        return error;
    }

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

// checks return value against function return type
static int check_return(SemanticContext *context, AstNode *returnStatement)
{
    if (context == NULL || returnStatement == NULL || returnStatement->kind != AST_RETURN)
    {
        return 99;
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

    // check one-line function body
    if (function->fnDef.body->kind != AST_BLOCK)
    {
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

    // if at the end must return from every branch
    if (lastStatement->kind == AST_IF)
    {
        if (!statement_ends_with_return(lastStatement))
        {
            return 6;
        }

        return 0;
    }

    DataType resultType = TYPE_NONE;

    // these statements produce unit
    if (lastStatement->kind == AST_VAR_DEF || lastStatement->kind == AST_ASSIGN || lastStatement->kind == AST_WHILE)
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

        list_delete_first(&context->scopes);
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

    if (statement->kind == AST_VAR_DEF || statement->kind == AST_ASSIGN || statement->kind == AST_WHILE)
    {
        *type = TYPE_UNIT;
        return 0;
    }

    return get_expression_type(context, statement, type);
}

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
            if (lastStatement->kind == AST_VAR_DEF || lastStatement->kind == AST_ASSIGN || lastStatement->kind == AST_WHILE)
            {
                resultType = TYPE_UNIT;
            }

            else if (lastStatement->kind == AST_IF)
            {
                int error = get_if_branch_type(context, lastStatement, &resultType);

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

// adds function parameter to the local symbol table
static int add_parameter(Symtable **table, AstNode *parameter)
{
    // check if parameter node is valid
    if (parameter == NULL || parameter->kind != AST_PARAM || parameter->param.type == NULL || parameter->param.type->kind != AST_TYPE)
    {
        return 99;
    }

    // parameter name cannot already exist in this scope
    if (symtable_get_member(*table, parameter->param.name) != NULL)
    {
        return 4;
    }

    // create new local symbol
    SymtableMember member = {0};

    member.id = parameter->param.name;
    member.dataType = parameter->param.type->type.base;
    member.var.expectedDataType = parameter->param.type->type.base;

    // function parameters cannot be modified
    member.var.isModifiable = false;

    // add parameter to the local table
    symtable_add_member(table, member);

    return 0;
}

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

    // variable with the same name already exists in this scope
    if (symtable_get_member(*table, varDef->varDef.name) != NULL)
    {
        return 4;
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
    symtable_add_member(table, member);

    return 0;
}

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

                list_delete_first(&context->scopes);
            }
            else
            {
                // create temporary scope for one-line function parameters
                Symtable *localTable = symtable_new();

                list_prepend(&context->scopes, localTable);

                for (size_t j = 0; j < function->fnDef.params.count; j++)
                {
                    error = add_parameter(&localTable, function->fnDef.params.items[j]);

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

                list_delete_first(&context->scopes);
                symtable_free(localTable);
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
            // check initializer before adding the variable
            if (statement->varDef.init != NULL)
            {
                int error = check_expression_identifiers(context, statement->varDef.init);

                if (error != 0)
                {
                    return error;
                }
            }

            // get initializer type
            DataType initType = TYPE_NONE;

            if (statement->varDef.init != NULL)
            {
                int error = get_expression_type(context, statement->varDef.init, &initType);

                if (error != 0)
                {
                    return error;
                }
            }

            // check explicitly specified type
            if (statement->varDef.type != NULL && initType != TYPE_NONE && !types_compatible(statement->varDef.type->type.base, initType))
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

        // standalone expression
        else if (statement->kind == AST_ID || statement->kind == AST_BINARY || statement->kind == AST_UNARY || statement->kind == AST_CALL)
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
            if (statement->ifStmt.thenBranch != NULL && statement->ifStmt.thenBranch->kind == AST_BLOCK)
            {
                error = process_nested_block(context, statement->ifStmt.thenBranch);

                if (error != 0)
                {
                    return error;
                }
            }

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

                if (elseBranch->ifStmt.thenBranch != NULL && elseBranch->ifStmt.thenBranch->kind == AST_BLOCK)
                {
                    error = process_nested_block(context, elseBranch->ifStmt.thenBranch);

                    if (error != 0)
                    {
                        return error;
                    }
                }

                elseBranch = elseBranch->ifStmt.elseBranch;
            }

            // final else branch has its own scope
            if (elseBranch != NULL && elseBranch->kind == AST_BLOCK)
            {
                error = process_nested_block(context, elseBranch);

                if (error != 0)
                {
                    return error;
                }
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

            // while body has its own scope
            if (statement->whileStmt.body != NULL && statement->whileStmt.body->kind == AST_BLOCK)
            {
                error = process_nested_block(context, statement->whileStmt.body);

                if (error != 0)
                {
                    return error;
                }
            }
        }
    }

    return 0;
}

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
        list_delete_first(&context->scopes);
        symtable_free(localTable);
        return error;
    }

    // keep table in the ast block
    block->block.localSymtable = localTable;

    // leave the scope
    list_delete_first(&context->scopes);

    return 0;
}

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

            if (reaches_function(context, function->fnDef.body, dependency->fnDef.name, visited))
            {
                ready = false;
                break;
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
            int error = add_parameter(&localTable, function->fnDef.params.items[j]);

            // update table pointer stored in the current scope
            context->scopes->head->data = localTable;

            if (error != 0)
            {
                list_delete_first(&context->scopes);
                symtable_free(localTable);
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
                list_delete_first(&context->scopes);
                symtable_free(localTable);
                free(processed);
                return error;
            }

            // infer return type if it was not specified
            error = infer_function_return_type(context, function);

            if (error != 0)
            {
                list_delete_first(&context->scopes);
                symtable_free(localTable);
                free(processed);
                return error;
            }

            // check implicit function result
            error = check_function_body_result(context, function);

            if (error != 0)
            {
                list_delete_first(&context->scopes);
                symtable_free(localTable);
                free(processed);
                return error;
            }

            // keep the local table in the function body
            function->fnDef.body->block.localSymtable = localTable;

            // remove scope from active scopes
            list_delete_first(&context->scopes);
        }
        else
        {
            // infer return type from one-line body
            int error = infer_function_return_type(context, function);

            if (error != 0)
            {
                list_delete_first(&context->scopes);
                symtable_free(localTable);
                free(processed);
                return error;
            }

            // check explicit return type of one-line body
            error = check_function_body_result(context, function);

            if (error != 0)
            {
                list_delete_first(&context->scopes);
                symtable_free(localTable);
                free(processed);
                return error;
            }

            // body is not a block so the temporary table is not needed
            list_delete_first(&context->scopes);
            symtable_free(localTable);
        }
    }

    free(processed);

    // no function is active anymore
    context->currentFunction = NULL;

    return 0;
}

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

    // active scope list is no longer needed
    list_delete_all(&context.scopes);

    return error;
}