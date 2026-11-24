/**
* @file linked_list.h
 * @brief Linked list ADT, for use with symbol tables
 * Project: Compiler IFJ26
 *
 * @author Bartolomej Pechacek <240191>
 */

#ifndef IFJ_IAL_LINKED_LIST_H
#define IFJ_IAL_LINKED_LIST_H

typedef struct ListEntry ListEntry;
/**
 * @brief List entry
 */
struct ListEntry
{
    void* data;
    ListEntry* next;
    int position; ///< Incremented with each addition to list, serves to track indentation level
};
/**
 * @brief Linked list, intended for use with symbol tables. First member is the innermost scope (most indented).
 */
typedef struct LinkedList
{
    ListEntry* head;
    int length;
} LinkedList;

/**
 * @brief Creates empty linked list. Exits on allocation fail.
 * @return Pointer to the new list
 */
LinkedList * list_create_empty();

/**
 * @brief Creates linked list, filling first entry with data. Exits on allocation fail or incorrect parameter passed.
 * @param data
 * @return Pointer to modified list
 */
LinkedList * list_create_first(void* data);

/**
 * @brief Adds new entry to the beginning of the list. Exits on incorrect parameters passed.
 * @param list Existing list to prepend new entry to
 * @param data
 * @return Pointer to entry added
 */
ListEntry * list_prepend(LinkedList** list, void* data);

/**
 * @brief Deletes first entry from list. Exits on incorrect parameter passed. Does nothing when empty list is passed.
 * @param list Existing list to delete first entry from
 * @param deletedEntry Returns deleted entry here, to be freed by caller
 * @return 0 or error code
 */
int list_delete_first(LinkedList** list, ListEntry** deletedEntry);

// /**
//  * @brief Deletes entire list. Exits on incorrect parameter passed.
//  * @param list Existing list to delete
//  * @return 0 if successful
//  */
// int list_delete_all(LinkedList** list);

#endif // IFJ_IAL_LINKED_LIST_H
