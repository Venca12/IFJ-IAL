/**
 * @file precedence_table.h
 * @brief precedence operators for parsing precedence table
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#ifndef IFJ26_PRECEDENCE_OPERATOR_H
#define IFJ26_PRECEDENCE_OPERATOR_H
/**
 * @brief enum of operators used for precedence table parsing
 */
typedef enum
{
    PREC_PLUS,
    PREC_MINUS,
    PREC_UNARY_MINUS,
    PREC_STAR,
    PREC_DIVIDE,
    PREC_LESS,
    PREC_GREATER,
    PREC_LESS_EQUAL,
    PREC_GREATER_EQUAL,
    PREC_EQUAL,
    PREC_NOT_EQUAL,
    PREC_AND,
    PREC_OR,
    PREC_NOT,
    PREC_IDENTIFIER,
    PREC_LEFT_PAREN,
    PREC_RIGHT_PAREN,
    PREC_EOL
} PrecOp; //

#endif // IFJ26_PRECEDENCE_OPERATOR_H
