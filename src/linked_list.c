/**
* @file linked_list.c
 * @brief Linked list ADT, for use with symbol tables
 * Project: Compiler IFJ26
 *
 * @author Bartolomej Pechacek <240191>
 */
#include "linked_list.h"
#include <stdlib.h>
#include <stdio.h>

static void out_of_memory(char* fnName)
{
    fprintf(stderr, "ERROR: %s: Out of memory.\n", fnName);
    exit(99);
}

LinkedList* list_create_empty()
{
    LinkedList* list = (LinkedList*)malloc(sizeof(LinkedList));
    if (list == NULL)
    {
        out_of_memory("list_create_empty");
    }

    list->head = NULL;
    list->length = 0;

    return list;
}

LinkedList* list_create_first(void* data)
{
    if (data == NULL)
    {
        fprintf(stderr, "ERROR: list_create_first(): Invalid data passed to function.\n");
        exit(99);
    }
    LinkedList* list = (LinkedList*)malloc(sizeof(LinkedList));
    if (list == NULL)
    {
        out_of_memory("list_create_first");
    }
    ListEntry* entry = (ListEntry*)malloc(sizeof(ListEntry));
    if (entry == NULL)
    {
        out_of_memory("list_create_first");
    }

    entry->data = data;
    entry->next = NULL;
    entry->position = 0;

    list->head = entry;
    list->length = 1;

    return list;
}

ListEntry* list_prepend(LinkedList** list, void* data)
{
    if (data == NULL || list == NULL || *list == NULL)
    {
        fprintf(stderr, "ERROR: list_prepend(): Invalid parameters passed to function.\n");
        exit(99);
    }
    ListEntry* entry = malloc(sizeof(ListEntry));
    if (entry == NULL)
    {
        out_of_memory("list_prepend");
    }

    entry->data = data;
    entry->position = (*list)->length;
    entry->next = (*list)->head;

    (*list)->head = entry;
    (*list)->length++;

    return entry;
}

int list_delete_first(LinkedList** list, ListEntry** deletedEntry)
{
    if (list == NULL || *list == NULL)
    {
        fprintf(stderr, "ERROR: list_delete_first(): Invalid parameters passed to function.\n");
        return 99;
    }
    ListEntry* entry = (*list)->head;
    if (entry == NULL)
    {
        (*list)->length = 0; // just to be sure
        return 99;
    }
    (*list)->head = entry->next;
    (*list)->length--;
    *deletedEntry = entry;
    return 0;
}

// TODO: commented this out for the time, check whether list is used for anything else other than tables, then it would be problematic to free the data
// int list_delete_all(LinkedList** list)
// {
//     if (list == NULL || *list == NULL)
//     {
//         fprintf(stderr, "ERROR: list_delete_all(): Invalid parameters passed to function.\n");
//         exit(99);
//     }
//     while ((*list)->head != NULL)
//     {
//         list_delete_first(list);
//     }
//     free(*list);
//     *list = NULL;
//     return 0;
// }