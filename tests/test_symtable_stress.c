/**
* @file test_symtable_stress.c
* @brief Stress testing symtable with different hash functions (FNV1/a, CRC32, and two variants of Meiyan FNV).
* Testing dataset acquired from https://www.kaggle.com/datasets/bharatmane/multi-language-open-source-code-identifier-dataset
 * Project: Compiler IFJ26
 *
 * @author Bartolomej Pechacek <240191>
 */

#ifdef __STDC_ALLOC_LIB__
#define __STDC_WANT_LIB_EXT2__ 1
#else
#define _POSIX_C_SOURCE 200809L
#endif

#include "../src/symtable.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <time.h>

#define MAX_IDENTIF_LEN 160 // longest entry in dataset is 158 + some wiggle room

#ifndef TEST_FILENAME
#define TEST_FILENAME "test_files/consolidated_identifiers_all_no_dups.csv"
#endif

int test(FILE* testFile, HashType hashType, uint64_t offset, uint64_t prime, int* collisionCount)
{
    Symtable* symtable = symtable_new();
    SymtableMember symtableMember;

    char id[MAX_IDENTIF_LEN];
    while (fscanf(testFile, "%159s", id) != EOF)
    {
        symtableMember.id = id;
        // printf("Adding member with id %s\n", symtableMember.id);
        symtable_add_member(&symtable, symtableMember, hashType, collisionCount, offset, prime);
    }
    int count = symtable->count;
    symtable_free(symtable);
    return count;
}

int main(void)
{
    printf("Testing started\n");
    FILE* testFile = fopen(TEST_FILENAME, "r");
    if (!testFile)
    {
        printf("Failed to open file for reading\n");
        perror("failed to open file for reading");
        return 1;
    }

    HashType hashTypes[5] = {FNV1, FNV1a, CRC32, Meiyan, Meiyan2};
    uint64_t offsets[3] = {2166136261u, 14695981039346656037u, 2166136261u}; // 32bit, 64bit, Meiyan
    uint64_t primes[3] = {16777619u, 1099511628211u, 709607u}; // 32bit, 64bit, Meiyan

    printf("FNV VARIABLES TEST:\n");
    // Testing both FNV algos with different variables
    for (int i = 0; i < 2; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            uint64_t fnvOffset = offsets[j];
            uint64_t fnvPrime = primes[j];
            int collisionCount = 0;
            clock_t start, end;
            start = clock();
            int count = test(testFile, hashTypes[i], fnvOffset, fnvPrime, &collisionCount);
            rewind(testFile);
            for (int k = 0; k < 5; k++)
            {
                test(testFile, hashTypes[i], fnvOffset, fnvPrime, &collisionCount);
                rewind(testFile);
            }
            end = clock();
            double avgTime = ((end - start) / (double)CLOCKS_PER_SEC) / 5.0;
            printf("Added %d members\n", count);
            printf("PRIME = %" PRIu64 " OFFSET = %" PRIu64 ", average collision count: %d\n", fnvPrime, fnvOffset, collisionCount/5);
            printf("Average time = %f \n", avgTime);
        }
    }
    printf("======================================================================================\n\n\n");
    // testing other 3 algos, offset and prime does not matter here
    for (int i = 2; i < 5; i++)
    {
        int collisionCount = 0;
        clock_t start,end;
        start = clock();
        int count = test(testFile, hashTypes[i], offsets[0], primes[0], &collisionCount);
        rewind(testFile);
        for (int k = 0; k < 5; k++)
        {
            test(testFile, hashTypes[i], offsets[0], primes[0], &collisionCount);
            rewind(testFile);
        }
        end = clock();
        double avgTime = ((end - start) / (double)CLOCKS_PER_SEC) / 5.0;
        printf("Added %d members\n", count);
        printf("Average collision count: %d\n", collisionCount/5);
        printf("Average time = %f\n", avgTime);
    }

    return 0;
}