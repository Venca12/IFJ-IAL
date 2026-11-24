/**
 * @file semantic.h
 * @brief Interface for semantic analyzer of IFJ26
 * Project: Compiler IFJ26
 *
 * @author Zbynek Dohnalek <256465>
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

int semantic_analyze(AstNode *program);

#endif