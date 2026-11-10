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

/**
 * @brief FNV1/a adapted from: https://web.archive.org/web/20080413165613/http://isthe.com/chongo/tech/comp/fnv/ \n
 * CRC32: https://en.perfcode.com/c/examples/crc32 \n
 * Meiyan: https://github.com/exebook/hashdict.c \n
 * Meiyan2: http://www.sanmayce.com/Fastest_Hash/
 *
 * @param key string to be hashed
 * @param len length of the key string
 * @param hashToUse chooses hashing function
 * @param fnvOffset offset variable for both FNV1/a functions, no use in other functions
 * @param fnvPrime prime number used in both FNV1/a functions, no use in other functions
 */
static uint64_t computeHash( char *key, int len, HashType hashToUse, uint64_t fnvOffset, uint64_t fnvPrime ) // FNV-1 hash
{
    switch (hashToUse)
    {
    case FNV1:
    {
        char *p = key;
        uint64_t hash = fnvOffset; // 32bit offset basis = 2166136261

        for ( int i = 0; i < len; i++ )
        {
            hash = ( hash * fnvPrime ) ^ p[i]; // 32bit FNV prime = 16777619
        }

        return hash;
    }
    case FNV1a:
    {
        char *p = key;
        uint64_t hash = fnvOffset; // 32bit offset basis = 2166136261

        for ( int i = 0; i < len; i++ )
        {
            hash = ( hash ^ p[i] ) * fnvPrime; // 32bit FNV prime = 16777619
        }

        return hash;
    }
    case CRC32:
    {
        uint32_t crc = 0xffffffff;
        size_t i = 0;
        char *s = key;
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
    }
    case Meiyan:
    {
        typedef uint32_t* P;
        uint32_t h = 0x811c9dc5;
        while (len >= 8) {
            h = (h ^ ((((*(P)key) << 5) | ((*(P)key) >> 27)) ^ *(P)(key + 4))) * 0xad3e7;
            len -= 8;
            key += 8;
        }
#define tmp h = (h ^ *(uint16_t*)key) * 0xad3e7; key += 2;
        if (len & 4) { tmp tmp }
        if (len & 2) { tmp }
        if (len & 1) { h = (h ^ *key) * 0xad3e7; }
#undef tmp
        return h ^ (h >> 16);
    }
    case Meiyan2:
    {
#define ROL(x, n) (((x) << (n)) | ((x) >> (32-(n))))
        const unsigned PRIME = 709607;
        unsigned hash32 = 2166136261;
        const char *p = key;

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
    }
    default:
        exit(99);
    } // end switch
}

static void symtable_copy_members(Symtable *src, Symtable *dst, HashType hashToUse, uint64_t fnvOffset, uint64_t fnvPrime)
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
            unsigned tablePos = computeHash(src->members[i].id, strlen(src->members[i].id), hashToUse, fnvOffset, fnvPrime);

            while (dst->members[tablePos % dst->capacity].id != NULL) // if there is a collision, move to next free index
            {
                tablePos++;
            }

            dst->members[tablePos % dst->capacity] = src->members[i];
        }
    }
    dst->count = src->count;
}

static Symtable* symtable_grow(Symtable *symtable, HashType hashToUse, uint64_t fnvOffset, uint64_t fnvPrime)
{
    Symtable* newSymtable = symtable_new_custom(symtable->capacity * 2); // create new symtable with double the previous capacity
    symtable_copy_members(symtable, newSymtable, hashToUse, fnvOffset, fnvPrime); // copy all members to the new symbol table, so that the member distribution matches the new table capacity
    free(symtable->members);
    free(symtable); // destroy old table
    return newSymtable;
}

void symtable_add_member(Symtable **symtable, SymtableMember newMember, HashType hashToUse, int* collisionCount, uint64_t fnvOffset, uint64_t fnvPrime)
{
    SymtableMember *redefinition_check = symtable_get_member(*symtable, newMember.id, hashToUse, fnvOffset, fnvPrime);

    if (redefinition_check != NULL)
    {
        fprintf(stderr, "Variable redefinition\n");
        exit(4);
    }

    if ((*symtable)->count >= (int)round((*symtable)->capacity * 0.7))
    {
        *symtable = symtable_grow(*symtable, hashToUse, fnvOffset, fnvPrime);
    }

    unsigned tablePos = computeHash(newMember.id, strlen(newMember.id), hashToUse, fnvOffset, fnvPrime);

    while ((*symtable)->members[tablePos % (*symtable)->capacity].id != NULL) // if there is a collision, move to next free index
    {
        tablePos++;
        (*collisionCount)++;
    }

    (*symtable)->members[tablePos % (*symtable)->capacity] = newMember;
    (*symtable)->members[tablePos % (*symtable)->capacity].id = malloc(sizeof(char) * (strlen(newMember.id) + 1));

    for (size_t i = 0; i <= strlen(newMember.id); i++)
    {
        (*symtable)->members[tablePos % (*symtable)->capacity].id[i] = newMember.id[i];
    }

    (*symtable)->count++;
}

SymtableMember* symtable_get_member(Symtable *symtable, char *id, HashType hashToUse, uint64_t fnvOffset, uint64_t fnvPrime)
{
    unsigned tablePos = computeHash(id, strlen(id), hashToUse, fnvOffset, fnvPrime);
    SymtableMember* p = &symtable->members[tablePos % symtable->capacity];

    for (int i = 0; i < symtable->capacity; i++) // if the index does not contain member with matching key, search rest of the table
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