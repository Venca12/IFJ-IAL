/**
* @file symtable.h
 * @brief symbol table for IFJ26
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#ifndef START_CAPACITY
#define START_CAPACITY 1024
#endif

#include <stdbool.h>
#include <stdint.h>
typedef enum DataType
{
    TYPE_NONE,    ///< type not known yet – for semantic analysis (an omitted type is a NULL pointer in the AST)
    TYPE_INT,     ///< Int
    TYPE_DOUBLE,  ///< Double
    TYPE_STRING,  ///< String
    TYPE_UNIT,    ///< Unit
    TYPE_BOOLEAN, ///< [BOOLTHEN] Boolean
    TYPE_FUNC,    ///< [LAMBDAS] function type (T1, T2) => R – parameter and result types are in the AST_TYPE node
} DataType;


typedef enum HashType
{
    FNV1,
    FNV1a,
    CRC32,
    Meiyan,
    Meiyan2
} HashType;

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
            bool isModifiable;
            int value;
        } varInt;
        struct
        {
            bool isModifiable;
            double value;
        }varDouble;
        struct
        {
            bool isModifiable;
            char* value;
        }varString;
        struct
        {
            bool isModifiable;
        }varUnit;
        struct
        {
            bool isModifiable;
            bool value;
        }varBoolean;
        struct
        {
            DataType expectedReturnType;
            DataType returnType;
            int numOfParams;
            bool isDefined;
        }func;
    };
}SymtableMember;

/**
 * @brief struct for symbol table
 */
typedef struct
{
    int count; ///< number of elements currently in the table
    int capacity;
    SymtableMember *members;
}Symtable;

Symtable* symtable_new();
void symtable_free(Symtable* symtable);
/**
 * @brief adds new member to symtable and grows it to 2x the previous capacity if needed
 */
void symtable_add_member(Symtable **symtable, SymtableMember newMember, HashType hashToUse, int* collisionCount, uint64_t fnvOffset, uint64_t fnvPrime);
SymtableMember* symtable_get_member(Symtable *symtable, char *id, HashType hashToUse, uint64_t fnvOffset, uint64_t fnvPrime);
/**
 * @brief initialise new symbol table with custom capacity, used when growing the table
 */
Symtable* symtable_new_custom(int capacity);
#endif // SYMTABLE_H
