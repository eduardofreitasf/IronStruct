/**
 * @file queue.h
 * @brief Public API for generic single-ended FIFO queue.
 */

#ifndef IRONSTRUCT_QUEUE_H
#define IRONSTRUCT_QUEUE_H

#include "ironstruct/common_defs.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Opaque pointer to the queue structure.
 */
typedef struct ironstruct_queue ironstruct_queue_t;

/**
 * @brief Creates a new dynamically allocated queue.
 *
 * @param out_queue  Pointer to receive the created queue. Must not be NULL.
 * @param destroy_fn Function pointer to destroy elements on dequeue or destruction, or NULL.
 * @param copy_fn    Function pointer to copy elements when cloning the queue, or NULL.
 * @param show_fn    Function pointer to show elements, or NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation failed.
 */
ironstruct_status_t ironstruct_queue_create(ironstruct_queue_t **out_queue,
                                            ironstruct_element_destroy_fn destroy_fn,
                                            ironstruct_element_copy_fn copy_fn,
                                            ironstruct_element_show_fn show_fn);

/**
 * @brief Destroys the queue, freeing all internally allocated memory and
 * invoking the destroy_fn on all remaining elements.
 *
 * @param queue Pointer to the queue to destroy.
 */
void ironstruct_queue_destroy(ironstruct_queue_t *queue);

/**
 * @brief Enqueues an item at the back of the queue.
 *
 * @param queue Pointer to the queue. Must not be NULL.
 * @param item  Pointer to the item to enqueue. Can be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if the internal buffer could not grow.
 */
ironstruct_status_t ironstruct_queue_enqueue(ironstruct_queue_t *queue, void *item);

/**
 * @brief Dequeues and returns the item at the front of the queue.
 *
 * Note: Ownership of the dequeued element is transferred to the caller;
 * the queue's destroy_fn is NOT invoked on the dequeued element.
 *
 * @param queue    Pointer to the queue. Must not be NULL.
 * @param out_item Pointer to receive the dequeued item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the queue is empty.
 */
ironstruct_status_t ironstruct_queue_dequeue(ironstruct_queue_t *queue, void **out_item);

/**
 * @brief Peeks at the item at the front of the queue without removing it.
 *
 * @param queue    Pointer to the queue. Must not be NULL.
 * @param out_item Pointer to receive the front item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the queue is empty.
 */
ironstruct_status_t ironstruct_queue_peek_front(const ironstruct_queue_t *queue, void **out_item);

/**
 * @brief Peeks at the item at the back of the queue without removing it.
 *
 * @param queue    Pointer to the queue. Must not be NULL.
 * @param out_item Pointer to receive the back item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the queue is empty.
 */
ironstruct_status_t ironstruct_queue_peek_back(const ironstruct_queue_t *queue, void **out_item);

/**
 * @brief Clears all elements from the queue, invoking destroy_fn on each.
 *
 * @param queue Pointer to the queue. Must not be NULL.
 */
void ironstruct_queue_clear(ironstruct_queue_t *queue);

/**
 * @brief Clones a queue, copying all elements in FIFO order using the configured copy_fn.
 *
 * @param src       Pointer to the source queue. Must not be NULL.
 * @param out_clone Pointer to receive the cloned queue. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ERROR if copy_fn is not configured.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation fails.
 */
ironstruct_status_t ironstruct_queue_clone(const ironstruct_queue_t *src,
                                           ironstruct_queue_t **out_clone);

/**
 * @brief Prints all elements from front to back using the configured show_fn.
 *
 * @param queue Pointer to the queue. Must not be NULL.
 */
void ironstruct_queue_show(const ironstruct_queue_t *queue);

/**
 * @brief Returns the number of elements currently in the queue.
 *
 * @param queue Pointer to the queue. Must not be NULL.
 * @return Number of elements.
 */
size_t ironstruct_queue_size(const ironstruct_queue_t *queue);

/**
 * @brief Checks if the queue is empty.
 *
 * @param queue Pointer to the queue. Must not be NULL.
 * @return true if the queue is empty, false otherwise.
 */
bool ironstruct_queue_is_empty(const ironstruct_queue_t *queue);

#endif /* IRONSTRUCT_QUEUE_H */
