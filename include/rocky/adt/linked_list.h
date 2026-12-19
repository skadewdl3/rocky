/** @defgroup Core Compiler core
 * @brief Shared compiler data structures and pipeline support.
 */

/**
 * @file linked_list.h
 * @brief Generic singly linked list (void * payloads).
 * @ingroup Core
 *
 * The list owns only its nodes. Callers own the data pointers.
 */

#ifndef ROCKY_ADT_LINKED_LIST_H
#define ROCKY_ADT_LINKED_LIST_H

/** One node in a singly linked list. */
typedef struct LinkedListNode LinkedListNode;
/** A list that stores caller-owned value pointers. */
typedef struct LinkedList LinkedList;

/** One node in the list's forward chain. */
struct LinkedListNode {
    void *data;          /**< Caller-owned value stored in this node. */
    LinkedListNode *next;/**< Next node, or NULL at the end. */
};

/**
 * A singly linked list. The list owns its nodes, but callers own each @c data
 * pointer. Indexes start at zero.
 */
struct LinkedList {
    int length;          /**< Number of nodes. */
    LinkedListNode *head; /**< First node, or NULL when the list is empty. */
};

/** @brief Creates an empty list, or returns NULL if allocation fails. */
LinkedList *create_linked_list(void);

/** @brief Frees all list nodes and the list; it does not free stored values. */
void free_linked_list(LinkedList *ll);

/**
 * @brief Gets the value at a zero-based index.
 * @return Stored value, or NULL for an invalid index or a stored NULL value.
 */
void *linked_list_get(LinkedList *ll, int index);

/** @brief Adds a value to the end of the list. Allocation failure is a no-op. */
void linked_list_append(LinkedList *ll, void *data);

/**
 * @brief Inserts a value before a zero-based index.
 *
 * An index equal to the list length adds the value at the end. Invalid indexes
 * and allocation failure leave the list unchanged.
 */
void linked_list_insert(LinkedList *ll, void *data, int index);

/** @brief Removes and returns the last value, or NULL if the list is empty. */
void *linked_list_pop(LinkedList *ll);

/**
 * @brief Removes and returns a value at a zero-based index.
 * @return Removed value, or NULL for an invalid index or a stored NULL value.
 */
void *linked_list_delete(LinkedList *ll, int index);

#endif /* ROCKY_ADT_LINKED_LIST_H */
