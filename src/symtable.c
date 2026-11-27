/**
 * @file symtable.c
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#include "symtable.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Symtable *symtable_new(void)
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

void symtable_free(Symtable *symtable)
{
    symtable->count = 0;
    for (size_t i = 0; i < symtable->capacity; i++)
    {
        if (symtable->members[i].id != NULL)
        {
            free(symtable->members[i].id);
        }
    }
    free(symtable->members);
    free(symtable);
}

// Algorithm adapted from: https://github.com/exebook/hashdict.c
static unsigned meiyan_hash(const char *key, int len)
{
    typedef uint32_t *P;
    uint32_t h = 2166136261;
    while (len >= 8)
    {
        h = (h ^ ((((*(P)key) << 5) | ((*(P)key) >> 27)) ^ *(P)(key + 4))) * 709607;
        len -= 8;
        key += 8;
    }
#define tmp                                                                                                            \
    h = (h ^ *(uint16_t *)key) * 709607;                                                                               \
    key += 2;
    if (len & 4)
    {
        tmp tmp
    }
    if (len & 2)
    {
        tmp
    }
    if (len & 1)
    {
        h = (h ^ *key) * 709607;
    }
#undef tmp
    return h ^ (h >> 16);
}

static int symtable_copy_members(const Symtable *src, Symtable *dst)
{
    if (src == NULL || dst == NULL)
    {
        fprintf(stderr, "Error copying symtable\n");
        return 99;
    }

    for (size_t i = 0; i < src->capacity; i++)
    {
        if (src->members[i].id != NULL)
        {
            // rehash members to fit new table capacity
            unsigned tablePos = meiyan_hash(src->members[i].id, strlen(src->members[i].id));
            while (dst->members[tablePos % dst->capacity].id !=
                   NULL) // if there is a collision, move to next free index
            {
                tablePos++;
            }
            dst->members[tablePos % dst->capacity] = src->members[i];
        }
    }
    dst->count = src->count;
    return 0;
}

static Symtable *symtable_grow(Symtable *symtable)
{
    Symtable *newSymtable =
        symtable_new_custom(symtable->capacity * 2);          // create new symtable with double the previous capacity
    int error = symtable_copy_members(symtable, newSymtable); // copy all members to the new symbol table, so that the
                                                              // member distribution matches the new table capacity

    if (error != 0)
    {
        fprintf(stderr, "Error copying symtable\n");
        return NULL;
    }

    free(symtable->members);
    free(symtable); // destroy old table
    return newSymtable;
}

int symtable_add_member(Symtable **symtable, SymtableMember newMember)
{
    SymtableMember *redefinition_check = symtable_get_member(*symtable, newMember.id);

    if (redefinition_check != NULL)
    {
        fprintf(stderr, "Variable redefinition\n");
        return 4;
    }

    if ((*symtable)->count >= (int)round((*symtable)->capacity * 0.7))
    {
        *symtable = symtable_grow(*symtable);
        if (symtable == NULL)
        {
            fprintf(stderr, "Error copying symtable\n");
            return 99;
        }
    }

    unsigned tablePos = meiyan_hash(newMember.id, strlen(newMember.id));

    while ((*symtable)->members[tablePos % (*symtable)->capacity].id !=
           NULL) // if there is a collision, move to next free index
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
    return 0;
}

SymtableMember *symtable_get_member(const Symtable *symtable, const char *id)
{
    unsigned tablePos = meiyan_hash(id, strlen(id));
    SymtableMember *p = &symtable->members[tablePos % symtable->capacity];

    for (size_t i = 0; i < symtable->capacity;
         i++) // if the index does not contain member with matching key, search rest of the table
    {
        if (p->id == NULL)
        {
            return NULL;
        }
        if (strcmp(p->id, id) == 0)
        {
            return p;
        }

        tablePos++;
        p = &symtable->members[tablePos % symtable->capacity];
    }
    return NULL;
}

Symtable *symtable_new_custom(const int capacity)
{
    Symtable *newSymtable = malloc(sizeof(Symtable));
    if (newSymtable == NULL)
    {
        fprintf(stderr, "Error allocating symtable\n");
        return NULL;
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