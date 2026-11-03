/**
* @file ast.c
 * @brief Abstract syntax tree: node constructors and the cleanup registry
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

#include "ast.h"

#include <stdlib.h>
#include <string.h>

static void out_of_memory(void)
{
    fputs("interni chyba: dosla pamet\n", stderr);
    exit(99);
}

static char *copy_string(const char *s)
{
    if (s == NULL)
    {
        return NULL;
    }
    size_t size = strlen(s) + 1;
    char *copy = malloc(size);
    if (copy == NULL)
    {
        out_of_memory();
    }
    memcpy(copy, s, size);
    return copy;
}