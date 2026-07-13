/**
 * @file cdeque.h
 * @brief Public API for generic circular double-ended queue (circular doubly linked list).
 */

#ifndef IRONSTRUCT_CDEQUE_H
#define IRONSTRUCT_CDEQUE_H

#include "ironstruct/common_defs.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Opaque pointer to the circular double-ended queue structure.
 */
typedef struct ironstruct_cdeque ironstruct_cdeque_t;

/**
 * @brief Creates a new dynamically allocated circular double-ended queue.
 *
 * @param out_deque  Pointer to receive the created deque. Must not be NULL.
 * @param destroy_fn Function pointer to destroy elements on removal or destruction, or NULL.
 * @param copy_fn    Function pointer to copy elements when cloning the deque, or NULL.
 * @param show_fn    Function pointer to show elements, or NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation failed.
 */
ironstruct_status_t ironstruct_cdeque_create(ironstruct_cdeque_t **out_deque,
                                             ironstruct_element_destroy_fn destroy_fn,
                                             ironstruct_element_copy_fn copy_fn,
                                             ironstruct_element_show_fn show_fn);

/**
 * @brief Destroys the deque, freeing all internally allocated memory and
 * invoking the destroy_fn on all remaining elements.
 *
 * @param deque Pointer to the deque to destroy.
 */
void ironstruct_cdeque_destroy(ironstruct_cdeque_t *deque);

/**
 * @brief Pushes an item to the front of the deque.
 *
 * @param deque Pointer to the deque. Must not be NULL.
 * @param item  Pointer to the item to push. Can be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if a new node could not be allocated.
 */
ironstruct_status_t ironstruct_cdeque_push_front(ironstruct_cdeque_t *deque, void *item);

/**
 * @brief Pushes an item to the back of the deque.
 *
 * @param deque Pointer to the deque. Must not be NULL.
 * @param item  Pointer to the item to push. Can be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if a new node could not be allocated.
 */
ironstruct_status_t ironstruct_cdeque_push_back(ironstruct_cdeque_t *deque, void *item);

/**
 * @brief Pops the item at the front of the deque.
 *
 * Note: Ownership of the popped element is transferred to the caller;
 * the deque's destroy_fn is NOT invoked on the popped element.
 *
 * @param deque    Pointer to the deque. Must not be NULL.
 * @param out_item Pointer to receive the popped item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the deque is empty.
 */
ironstruct_status_t ironstruct_cdeque_pop_front(ironstruct_cdeque_t *deque, void **out_item);

/**
 * @brief Pops the item at the back of the deque.
 *
 * Note: Ownership of the popped element is transferred to the caller;
 * the deque's destroy_fn is NOT invoked on the popped element.
 *
 * @param deque    Pointer to the deque. Must not be NULL.
 * @param out_item Pointer to receive the popped item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the deque is empty.
 */
ironstruct_status_t ironstruct_cdeque_pop_back(ironstruct_cdeque_t *deque, void **out_item);

/**
 * @brief Peeks at the item at the front of the deque without removing it.
 *
 * @param deque    Pointer to the deque. Must not be NULL.
 * @param out_item Pointer to receive the front item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the deque is empty.
 */
ironstruct_status_t ironstruct_cdeque_peek_front(const ironstruct_cdeque_t *deque, void **out_item);

/**
 * @brief Peeks at the item at the back of the deque without removing it.
 *
 * @param deque    Pointer to the deque. Must not be NULL.
 * @param out_item Pointer to receive the back item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the deque is empty.
 */
ironstruct_status_t ironstruct_cdeque_peek_back(const ironstruct_cdeque_t *deque, void **out_item);

/**
 * @brief Clears all elements from the deque, invoking destroy_fn on each.
 *
 * @param deque Pointer to the deque. Must not be NULL.
 */
void ironstruct_cdeque_clear(ironstruct_cdeque_t *deque);

/**
 * @brief Clones a deque, copying all elements front-to-back using the configured copy_fn.
 *
 * @param src       Pointer to the source deque. Must not be NULL.
 * @param out_clone Pointer to receive the cloned deque. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ERROR if copy_fn is not configured.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation fails.
 */
ironstruct_status_t ironstruct_cdeque_clone(const ironstruct_cdeque_t *src,
                                            ironstruct_cdeque_t **out_clone);

/**
 * @brief Prints all elements from front to back using the configured show_fn.
 *
 * @param deque Pointer to the deque. Must not be NULL.
 */
void ironstruct_cdeque_show(const ironstruct_cdeque_t *deque);

/**
 * @brief Returns the number of elements currently in the deque.
 *
 * @param deque Pointer to the deque. Must not be NULL.
 * @return Number of elements.
 */
size_t ironstruct_cdeque_size(const ironstruct_cdeque_t *deque);

/**
 * @brief Checks if the deque is empty.
 *
 * @param deque Pointer to the deque. Must not be NULL.
 * @return true if the deque is empty, false otherwise.
 */
bool ironstruct_cdeque_is_empty(const ironstruct_cdeque_t *deque);

#endif /* IRONSTRUCT_CDEQUE_H */
