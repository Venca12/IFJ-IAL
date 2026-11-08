/**
 * @file symtable.c
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#include "symtable.h"
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

Symtable* symtable_new()
{
    Symtable *newSymtable = malloc(sizeof(Symtable));
    if (newSymtable == NULL)
    {
        fprintf(stderr, "Error allocating symtable\n");
        exit(99);
    }

    newSymtable->count = 0;
    newSymtable->capacity = START_CAPACITY;
    newSymtable->members = malloc(sizeof(SymtableMember) * START_CAPACITY);

    for (int i = 0; i < START_CAPACITY; i++)
    {
        newSymtable->members[i].id = NULL;
    }
    return newSymtable;
}

void symtable_free(Symtable* symtable)
{
    symtable->count = 0;
    for (int i = 0; i < symtable->capacity; i++)
    {
        if (symtable->members[i].id != NULL)
        {
            free(symtable->members[i].id);
        }
    }
    free(symtable->members);
    free(symtable);
}

// Algorithm adapted from: https://web.archive.org/web/20080413165613/http://isthe.com/chongo/tech/comp/fnv/
static unsigned fnv_hash( void *key, int len ) // FNV-1 hash
{
    unsigned char *p = key;
    unsigned hash = 2166136261; // 32bit offset basis

    for ( int i = 0; i < len; i++ )
    {
        hash = ( hash * 16777619 ) ^ p[i]; // 32bit FNV prime
    }

    return hash;
}

static void symtable_copy_members(Symtable *src, Symtable *dst)
{
    if (src == NULL || dst == NULL)
    {
        fprintf(stderr, "Error copying symtable\n");
        exit(99);
    }

    for (int i = 0; i < src->capacity; i++)
    {
        if (src->members[i].id != NULL)
        {
            // rehash members to fit new table capacity
            unsigned tablePos = fnv_hash(src->members[i].id, strlen(src->members[i].id));
            dst->members[tablePos % dst->capacity] = src->members[i];
        }
    }
    dst->count = src->count;
}

static Symtable* symtable_grow(Symtable *symtable)
{
    Symtable* newSymtable = symtable_new_custom(symtable->capacity * 2); // create new symtable with double the previous capacity
    symtable_copy_members(symtable, newSymtable); // copy all members to the new symbol table, so that the member distribution matches the new table capacity
    free(symtable->members);
    free(symtable); // destroy old table
    return newSymtable;
}

void symtable_add_member(Symtable **symtable, SymtableMember newMember)
{
    SymtableMember *redefinition_check = symtable_get_member(*symtable, newMember.id);

    if (redefinition_check != NULL)
    {
        fprintf(stderr, "Variable redefinition\n");
        exit(4);
    }

    if ((*symtable)->count >= (int)round((*symtable)->capacity * 0.7))
    {
        *symtable = symtable_grow(*symtable);
    }

    unsigned tablePos = fnv_hash(newMember.id, strlen(newMember.id));

    while ((*symtable)->members[tablePos % (*symtable)->capacity].id != NULL) // if there is a collision, move to next free index
    {
        tablePos++;
    }

    (*symtable)->members[tablePos % (*symtable)->capacity] = newMember;
    (*symtable)->members[tablePos % (*symtable)->capacity].id = malloc(sizeof(char) * (strlen(newMember.id) + 1));

    for (size_t i = 0; i <= strlen(newMember.id); i++)
    {
        (*symtable)->members[tablePos % (*symtable)->capacity].id[i] = newMember.id[i];
    }

    (*symtable)->count++;
}

SymtableMember* symtable_get_member(Symtable *symtable, char *id)
{
    unsigned tablePos = fnv_hash(id, strlen(id));
    SymtableMember* p = &symtable->members[tablePos % symtable->capacity];
    if (p->id == NULL)
    {
        return NULL;
    }

    for (int i = 0; i < symtable->capacity; i++) // if the index does not contain member with matching key, search rest of the table
    {
        if (strcmp(p->id, id) == 0)
        {
            return p;
        }
        tablePos++;
        p = &symtable->members[tablePos % symtable->capacity];
    }
    return NULL;
}

Symtable * symtable_new_custom(const int capacity)
{
    Symtable *newSymtable = malloc(sizeof(Symtable));
    if (newSymtable == NULL)
    {
        fprintf(stderr, "Error allocating symtable\n");
        exit(99);
    }

    newSymtable->count = 0;
    newSymtable->capacity = capacity;
    newSymtable->members = malloc(sizeof(SymtableMember) * capacity);

    for (int i = 0; i < capacity; i++)
    {
        newSymtable->members[i].id = NULL;
    }
    return newSymtable;
}