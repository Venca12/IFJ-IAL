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
    char *id; ///< name of this member (variable, constant, function)
    DataType dataType;
    union {
        struct
        {
            DataType expectedDataType; ///< expected type of this variable, used for type control
            bool isModifiable;         ///< used to determine if value is constant or variable
        } var;
        struct
        {
            DataType expectedReturnType; ///< expected return type of this function, used for type control
            DataType returnType;         ///< real type of this variable, used for type control
            DataType *paramTypes;        ///< data types of all parameters of this function
            size_t numOfParams;          ///< how many parameters this function requires
            bool isDefined;              ///< used for redefinition checking
            bool isBuiltIn;              ///< determines if this function is built in or defined by user
        } func;
        struct
        {
            size_t numOfOccurrences; ///< counts how many
        } defCounter;                // for code generator labels
    };
} SymtableMember;

/**
 * @brief struct for symbol table
 */
typedef struct
{
    size_t count; ///< number of elements currently in the table
    size_t capacity;
    SymtableMember *members;
} Symtable;
/**
 * @brief creates a new symbol table
 */
Symtable *symtable_new();
/**
 * @brief destroys a symbol table
 * @param symtable symtable to destroy
 */
void symtable_free(Symtable *symtable);
/**
 * @brief adds new member to symtable and grows it to 2x the previous capacity if needed
 * @param symtable adds member to this symtable
 * @param newMember symtable member to be added
 * @return != 0 if there is an error
 */
int symtable_add_member(Symtable **symtable, SymtableMember newMember);
/**
 * @brief adds new member to symtable and grows it to 2x the previous capacity if needed
 * @param symtable table where the member should be stored
 * @param id name of variable/constant/function to get from table
 * @return != 0 if there is an error
 */
SymtableMember *symtable_get_member(const Symtable *symtable, const char *id);
/**
 * @brief initialise new symbol table with custom capacity, used when growing the table
 * @param capacity of the newly created table
 */
Symtable *symtable_new_custom(int capacity);
#endif // SYMTABLE_H
