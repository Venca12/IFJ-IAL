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
#ifndef FNV_OFFSET
#define FNV_OFFSET 2166136261
#endif
#ifndef FNV_PRIME
#define FNV_PRIME 16777619
#endif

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
static unsigned computeHash( void *key, int len ) // FNV-1 hash
{
#ifdef USE_FNV
    unsigned char *p = key;
    unsigned hash = FNV_OFFSET; // 32bit offset basis = 2166136261

    for ( int i = 0; i < len; i++ )
    {
        hash = ( hash * FNV_PRIME ) ^ p[i]; // 32bit FNV prime = 16777619
    }

    return hash;
#elifdef USE_FNV1A
    unsigned char *p = key;
    unsigned hash = FNV_OFFSET; // 32bit offset basis = 2166136261

    for ( int i = 0; i < len; i++ )
    {
        hash = ( hash ^ p[i] ) * FNV_PRIME; // 32bit FNV prime = 16777619
    }

    return hash;
#elifdef USE_CRC
    uint32_t crc = 0xffffffff;
    size_t i = 0;
    while (s[i] != '\0')
    {
        uint8_t byte = s[i];
        crc = crc ^ byte;
        for (uint8_t j = 8; j > 0; --j)
        {
            crc = (crc >> 1) ^ (0xEDB88320 & (-(crc & 1)));
        }
        i++;
    }
    return crc ^ 0xffffffff;
#elifdef USE_MEIYAN
    typedef uint32_t* P;
    uint32_t h = 0x811c9dc5;
    while (count >= 8) {
        h = (h ^ ((((*(P)key) << 5) | ((*(P)key) >> 27)) ^ *(P)(key + 4))) * 0xad3e7;
        count -= 8;
        key += 8;
    }
#define tmp h = (h ^ *(uint16_t*)key) * 0xad3e7; key += 2;
    if (count & 4) { tmp tmp }
    if (count & 2) { tmp }
    if (count & 1) { h = (h ^ *key) * 0xad3e7; }
#undef tmp
    return h ^ (h >> 16);
#elifdef USE_MEIYAN2
#define ROL(x, n) (((x) << (n)) | ((x) >> (32-(n))))
    const unsigned PRIME = 709607;
    unsigned hash32 = 2166136261;
    const char *p = str;

    // Idea comes from Igor Pavlov's 7zCRC, thanks.
    /*
        for(; wrdlen && ((unsigned)(ptrdiff_t)p&3); wrdlen -= 1, p++) {
            hash32 = (hash32 ^ *p) * PRIME;
        }
    */
    for(; len >= 2*sizeof(uint32_t); len -= 2*sizeof(uint32_t), p += 2*sizeof(uint32_t)) {
        hash32 = (hash32 ^ (ROL(*(uint32_t *)p,5)^*(uint32_t *)(p+4))) * PRIME;
    }
    // Cases: 0,1,2,3,4,5,6,7
    if (len & sizeof(uint32_t)) {
        //		hash32 = (hash32 ^ *(uint32_t*)p) * PRIME;
        //		p += sizeof(uint32_t);
        hash32 = (hash32 ^ *(uint16_t*)p) * PRIME;
        p += sizeof(uint16_t);
        hash32 = (hash32 ^ *(uint16_t*)p) * PRIME;
        p += sizeof(uint16_t);
    }
    if (len & sizeof(uint16_t)) {
        hash32 = (hash32 ^ *(uint16_t*)p) * PRIME;
        p += sizeof(uint16_t);
    }
    if (len & 1)
        hash32 = (hash32 ^ *p) * PRIME;

    return hash32 ^ (hash32 >> 16);
#undef ROL
#endif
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