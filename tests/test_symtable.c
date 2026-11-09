/**
* @file test_symtable_grow.c
* @brief test for symtable functions
 * Project: Compiler IFJ26
 *
 * @author Klara Venhodova <240226>
 */

#include "../src/symtable.h"
#include "assert.h"
#include <stddef.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define TESTING_CAPACITY 1

int main()
{
    HashType hashType = FNV1;
    int collisionCount = 0;
    uint64_t fnvOffset = 2166136261;
    uint64_t fnvPrime = 16777619;
    Symtable *symtable = symtable_new_custom(TESTING_CAPACITY);
    SymtableMember testingMembers[3];
    printf("creating test symtable OK\n");

    testingMembers[0].id = "isFull";
    testingMembers[0].dataType = TYPE_BOOLEAN;
    testingMembers[0].varBoolean.value = true;
    testingMembers[0].varBoolean.isModifiable = true;
    testingMembers[1].id = "numberOfElements";
    testingMembers[1].varInt.value = 2;
    testingMembers[1].varInt.isModifiable = false;
    testingMembers[1].dataType = TYPE_INT;

    testingMembers[2].id = "SomeFunction";
    testingMembers[2].func.expectedReturnType = TYPE_BOOLEAN;
    testingMembers[2].func.returnType = TYPE_BOOLEAN;
    testingMembers[2].func.numOfParams = 0;
    testingMembers[2].dataType = TYPE_FUNC;

    printf("creating test members OK\n");

    // testing symtable_new
    assert(symtable != NULL);
    assert(symtable->capacity == TESTING_CAPACITY);
    assert(symtable->count == 0);

    printf("symtable_new init OK\n");

    assert(symtable->members != NULL);
    for (int i = 0; i < TESTING_CAPACITY; i++)
    {
        assert(symtable->members[i].id == NULL);
    }
    printf("symtable_new init members OK\n");

    // testing symtable_add
    symtable_add_member(&symtable, testingMembers[0], hashType, &collisionCount, fnvOffset, fnvPrime);

    assert(strcmp(symtable->members[0].id, testingMembers[0].id) == 0);
    printf("symtable_add new member id OK\n");

    assert(symtable->count == 1);
    printf("symtable_add count increase OK\n");

    // testing symtable_get
    SymtableMember *tempMember = symtable_get_member(symtable, testingMembers[0].id, hashType, fnvOffset, fnvPrime);

    assert(strcmp(symtable->members[0].id, tempMember->id) == 0);
    printf("symtable_find OK\n");

    // testing symtable_grow
    symtable_add_member(&symtable, testingMembers[1], hashType, &collisionCount, fnvOffset, fnvPrime);
    SymtableMember *tempMember1 = symtable_get_member(symtable, testingMembers[0].id, hashType, fnvOffset, fnvPrime);
    SymtableMember *tempMember2 = symtable_get_member(symtable, testingMembers[1].id, hashType, fnvOffset, fnvPrime);

    assert(symtable->count == 2);
    assert(tempMember1->id != NULL);
    assert(tempMember2->id != NULL);

    printf("symtable_grow count increase OK\n");

    assert(symtable->capacity == TESTING_CAPACITY * 2);
    printf("symtable_grow capacity increase OK\n");

    printf("___________symtable all tests OK___________\n");

    symtable_free(symtable);

    //==============================================================================================
    // TESTING OTHER HASHES
    //==============================================================================================
    HashType hashTypes[4] = {FNV1a, CRC32, Meiyan, Meiyan2};

    for (int i = 0; i < 4; i++)
    {
        Symtable *symtable = symtable_new();
        collisionCount = 0;

        // testing symtable_add
        symtable_add_member(&symtable, testingMembers[0], hashTypes[i], &collisionCount, fnvOffset, fnvPrime);

        // assert(strcmp(symtable->members[0].id, testingMembers[0].id) == 0);
        // printf("symtable_add new member id OK\n");

        assert(symtable->count == 1);
        printf("symtable_add count increase OK\n");

        // testing symtable_get
        SymtableMember *tempMember = symtable_get_member(symtable, testingMembers[0].id, hashTypes[i], fnvOffset, fnvPrime);

        assert(strcmp(testingMembers[0].id, tempMember->id) == 0);
        printf("symtable_find OK\n");
        printf("collision count = %d\n", collisionCount);
        symtable_free(symtable);
    }


    return 0;
}