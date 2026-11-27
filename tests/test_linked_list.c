/**
 * @file test_linked_list.c
 * @brief Tests to verify functionality of linked list methods
 * Project: Compiler IFJ26
 *
 * @author Bartolomej Pechacek <240191>
 */

#include "../src/linked_list.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    int a[3] = {1, 2, 3};

    LinkedList *list = list_create_empty();
    assert(list != NULL);
    assert(list->head == NULL);
    assert(list->length == 0);

    ListEntry *entry = list_prepend(&list, &a[0]);
    assert(list->head != NULL);
    assert(list->length == 1);
    assert(entry->data == &a[0]);

    ListEntry *deletedEntry;
    list_delete_first(&list, &deletedEntry);
    assert(list != NULL);
    assert(list->head == NULL);
    assert(list->length == 0);

    list_prepend(&list, &a[1]);
    list_prepend(&list, &a[2]);
    assert(list->head != NULL);
    assert(list->length == 2);
    assert(list->head->position == 1);

    // list_delete_all(&list);
    // assert(list == NULL);
    //
    // list = list_create_first(&a[0]);
    // assert(list != NULL);
    // assert(list->head != NULL);
    // assert(list->length == 1);
    // assert(list->head->position == 0);
    // assert(list->head->data == &a[0]);
    //
    // list_delete_all(&list);
    return 0;
}