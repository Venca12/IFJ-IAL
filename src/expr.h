/**
 * @file expr.h
 * @brief Entry point of precedence analysis of expressions (interface parser → expressions)
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

#ifndef EXPR_H
#define EXPR_H

#include "ast.h"
#include "parser.h"

AstNode *expr_parse(Parser *p);

#endif // EXPR_H