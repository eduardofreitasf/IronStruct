/**
 * @file slist.h
 * @brief Public API for generic singly linked list.
 */

#ifndef IRONSTRUCT_SLIST_H
#define IRONSTRUCT_SLIST_H

#include "ironstruct/common_defs.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Opaque pointer to the singly linked list structure.
 */
typedef struct ironstruct_slist ironstruct_slist_t;

/* --- Lifecycle --- */

/**
 * @brief Creates a new dynamically allocated singly linked list.
 *
 * @param out_list   Pointer to receive the created list. Must not be NULL.
 * @param destroy_fn Function pointer to destroy elements on removal or destruction, or NULL.
 * @param copy_fn    Function pointer to copy elements when cloning the list, or NULL.
 * @param show_fn    Function pointer to show elements, or NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation failed.
 */
ironstruct_status_t ironstruct_slist_create(ironstruct_slist_t **out_list,
                                            ironstruct_element_destroy_fn destroy_fn,
                                            ironstruct_element_copy_fn copy_fn,
                                            ironstruct_element_show_fn show_fn);

/**
 * @brief Destroys the list, freeing all internally allocated memory and
 * invoking the destroy_fn on all remaining elements.
 *
 * @param list Pointer to the list to destroy.
 */
void ironstruct_slist_destroy(ironstruct_slist_t *list);

/**
 * @brief Clears all elements from the list, invoking destroy_fn on each.
 *
 * @param list Pointer to the list. Must not be NULL.
 */
void ironstruct_slist_clear(ironstruct_slist_t *list);

/**
 * @brief Clones a list, copying all elements front-to-back using the configured copy_fn.
 *
 * @param src       Pointer to the source list. Must not be NULL.
 * @param out_clone Pointer to receive the cloned list. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ERROR if copy_fn is not configured.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation fails.
 */
ironstruct_status_t ironstruct_slist_clone(const ironstruct_slist_t *src,
                                           ironstruct_slist_t **out_clone);

/* --- Basic Operations --- */

/**
 * @brief Pushes an item to the front of the list.
 *
 * @param list Pointer to the list. Must not be NULL.
 * @param item Pointer to the item to push. Can be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if a new node could not be allocated.
 */
ironstruct_status_t ironstruct_slist_push_front(ironstruct_slist_t *list, void *item);

/**
 * @brief Pushes an item to the back of the list. O(1).
 *
 * @param list Pointer to the list. Must not be NULL.
 * @param item Pointer to the item to push. Can be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if a new node could not be allocated.
 */
ironstruct_status_t ironstruct_slist_push_back(ironstruct_slist_t *list, void *item);

/**
 * @brief Pops the item at the front of the list. O(1).
 *
 * Note: Ownership of the popped element is transferred to the caller;
 * the list's destroy_fn is NOT invoked on the popped element.
 *
 * @param list     Pointer to the list. Must not be NULL.
 * @param out_item Pointer to receive the popped item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the list is empty.
 */
ironstruct_status_t ironstruct_slist_pop_front(ironstruct_slist_t *list, void **out_item);

/**
 * @brief Pops the item at the back of the list. O(N).
 *
 * Note: Ownership of the popped element is transferred to the caller;
 * the list's destroy_fn is NOT invoked on the popped element.
 *
 * @param list     Pointer to the list. Must not be NULL.
 * @param out_item Pointer to receive the popped item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the list is empty.
 */
ironstruct_status_t ironstruct_slist_pop_back(ironstruct_slist_t *list, void **out_item);

/**
 * @brief Peeks at the item at the front of the list without removing it. O(1).
 *
 * @param list     Pointer to the list. Must not be NULL.
 * @param out_item Pointer to receive the front item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the list is empty.
 */
ironstruct_status_t ironstruct_slist_peek_front(const ironstruct_slist_t *list, void **out_item);

/**
 * @brief Peeks at the item at the back of the list without removing it. O(1).
 *
 * @param list     Pointer to the list. Must not be NULL.
 * @param out_item Pointer to receive the back item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the list is empty.
 */
ironstruct_status_t ironstruct_slist_peek_back(const ironstruct_slist_t *list, void **out_item);

/* --- Index-based Operations --- */

/**
 * @brief Inserts an item at the specified index.
 *
 * Index 0 is equivalent to push_front, and index equal to size is equivalent to push_back.
 *
 * @param list  Pointer to the list. Must not be NULL.
 * @param index The index at which to insert. Must be <= size.
 * @param item  Pointer to the item to insert. Can be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if index is out of bounds.
 * @return IRONSTRUCT_ALLOC_FAILURE if a new node could not be allocated.
 */
ironstruct_status_t ironstruct_slist_insert_at(ironstruct_slist_t *list, size_t index, void *item);

/**
 * @brief Removes the item at the specified index.
 *
 * Note: Ownership of the removed element is transferred to the caller via @p out_item.
 * Pass NULL for @p out_item to discard and invoke destroy_fn instead.
 *
 * @param list     Pointer to the list. Must not be NULL.
 * @param index    The index of the element to remove. Must be < size.
 * @param out_item Pointer to receive the removed item, or NULL to destroy it.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if index is out of bounds.
 */
ironstruct_status_t
ironstruct_slist_remove_at(ironstruct_slist_t *list, size_t index, void **out_item);

/**
 * @brief Retrieves the item at the specified index without removing it.
 *
 * @param list     Pointer to the list. Must not be NULL.
 * @param index    The index of the element to retrieve. Must be < size.
 * @param out_item Pointer to receive the item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if index is out of bounds.
 */
ironstruct_status_t
ironstruct_slist_get_at(const ironstruct_slist_t *list, size_t index, void **out_item);

/* --- Functional Utilities --- */

/**
 * @brief Creates a new list containing the first 'n' elements of the source list.
 * Elements are deeply copied using the configured copy_fn.
 * If n is greater than the size of the list, it will take all elements.
 *
 * @param list      Pointer to the source list. Must not be NULL.
 * @param n         The number of elements to take.
 * @param out_taken Pointer to receive the new list. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ERROR if copy_fn is not configured.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation fails.
 */
ironstruct_status_t
ironstruct_slist_take(const ironstruct_slist_t *list, size_t n, ironstruct_slist_t **out_taken);

/**
 * @brief Creates a new list containing all elements except the first 'n'.
 * Elements are deeply copied using the configured copy_fn.
 * If n is greater than the size of the list, it will return an empty list.
 *
 * @param list        Pointer to the source list. Must not be NULL.
 * @param n           The number of elements to drop.
 * @param out_dropped Pointer to receive the new list. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ERROR if copy_fn is not configured.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation fails.
 */
ironstruct_status_t
ironstruct_slist_drop(const ironstruct_slist_t *list, size_t n, ironstruct_slist_t **out_dropped);

/**
 * @brief Partitions the list into two new lists based on a predicate function.
 * Elements returning true go to 'out_true', false to 'out_false'.
 * Elements are deeply copied using the configured copy_fn.
 *
 * @param list      Pointer to the source list. Must not be NULL.
 * @param predicate Pointer to the predicate function. Must not be NULL.
 * @param out_true  Pointer to receive the list of elements satisfying the predicate.
 * @param out_false Pointer to receive the list of elements not satisfying the predicate.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ERROR if copy_fn is not configured.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation fails.
 */
ironstruct_status_t ironstruct_slist_partition(const ironstruct_slist_t *list,
                                               ironstruct_element_predicate_fn predicate,
                                               ironstruct_slist_t **out_true,
                                               ironstruct_slist_t **out_false);

/* --- Utilities --- */

/**
 * @brief Prints all elements from front to back using the configured show_fn.
 *
 * @param list Pointer to the list. Must not be NULL.
 */
void ironstruct_slist_show(const ironstruct_slist_t *list);

/**
 * @brief Returns the number of elements currently in the list.
 *
 * @param list Pointer to the list. Must not be NULL.
 * @return Number of elements.
 */
size_t ironstruct_slist_size(const ironstruct_slist_t *list);

/**
 * @brief Checks if the list is empty.
 *
 * @param list Pointer to the list. Must not be NULL.
 * @return true if the list is empty, false otherwise.
 */
bool ironstruct_slist_is_empty(const ironstruct_slist_t *list);

#endif /* IRONSTRUCT_SLIST_H */
