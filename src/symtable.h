/**
* @file symtable.h
 * @brief symbol table for IFJ26 implemented via hashtable using the meiyan hashing function
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#ifndef START_CAPACITY
#define START_CAPACITY 1024
#include <stddef.h>
#endif

#include <stdbool.h>

typedef enum DataType
{
    TYPE_NONE,    ///< type not known yet – for semantic analysis (an omitted type is a NULL pointer in the AST)
    TYPE_INT,     ///< Int
    TYPE_DOUBLE,  ///< Double
    TYPE_STRING,  ///< String
    TYPE_UNIT,    ///< Unit
    TYPE_BOOLEAN, ///< [BOOLTHEN] Boolean
    TYPE_FUNC,    ///< [LAMBDAS] function type (T1, T2) => R – parameter and result types are in the AST_TYPE node
    TYPE_ANY      ///< For use in built-in functions (print, toStr)
} DataType;



/**
 * @brief struct for symbol table members
 */
typedef struct
{
    char* id;
    DataType dataType;
    union
    {
        struct
        {
            DataType expectedDataType; // for type control
            bool isModifiable;
        }var;
        struct
        {
            DataType expectedReturnType; // for type control
            DataType returnType;
            DataType* paramTypes;
            size_t numOfParams;
            bool isDefined;
            bool isBuiltIn;
        }func;
        struct
        {
            size_t numOfOccurrences;
        }defCounter; // for code generator labels
    };
}SymtableMember;

/**
 * @brief struct for symbol table
 */
typedef struct
{
    size_t count; ///< number of elements currently in the table
    size_t capacity;
    SymtableMember* members;
}Symtable;

Symtable* symtable_new();
void symtable_free(Symtable* symtable);
/**
 * @brief adds new member to symtable and grows it to 2x the previous capacity if needed
 */
int symtable_add_member(Symtable** symtable, SymtableMember newMember);
SymtableMember* symtable_get_member(const Symtable* symtable, const char* id);
/**
 * @brief initialise new symbol table with custom capacity, used when growing the table
 */
Symtable* symtable_new_custom(int capacity);
#endif // SYMTABLE_H
