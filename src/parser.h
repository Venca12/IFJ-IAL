/**
* @file parser.h
 * @brief Syntactic analysis of statements (recursive descent)
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"


typedef struct Parser
{
    Token tok;     //current token
    Token nextTok; //token after current token
    Token peek2;   //token after nextTok for lambdas
    int error;

    Lexer *lexer;
    Token *owned;
    size_t ownedCount;
    size_t ownedCap;
} Parser;


#endif