/**
 * @file vector.h
 * @brief Public API for generic dynamic array vector.
 */

#ifndef IRONSTRUCT_VECTOR_H
#define IRONSTRUCT_VECTOR_H

#include "ironstruct/common_defs.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Opaque pointer to the vector structure.
 */
typedef struct ironstruct_vector ironstruct_vector_t;

/**
 * @brief Creates a new dynamically allocated vector.
 *
 * @param out_vector Pointer to receive the created vector. Must not be NULL.
 * @param destroy_fn Function pointer to destroy elements on removal or destruction, or NULL.
 * @param copy_fn    Function pointer to copy elements when cloning the vector, or NULL.
 * @param show_fn    Function pointer to show elements, or NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation failed.
 */
ironstruct_status_t ironstruct_vector_create(ironstruct_vector_t **out_vector,
                                             ironstruct_element_destroy_fn destroy_fn,
                                             ironstruct_element_copy_fn copy_fn,
                                             ironstruct_element_show_fn show_fn);

/**
 * @brief Destroys the vector, freeing all internally allocated memory and
 * invoking the destroy_fn on all remaining elements.
 *
 * @param vector Pointer to the vector to destroy.
 */
void ironstruct_vector_destroy(ironstruct_vector_t *vector);

/**
 * @brief Pre-allocates capacity for at least @p capacity elements.
 *
 * Does nothing if the current capacity is already sufficient.
 * Useful to avoid repeated reallocations when the final size is known upfront.
 *
 * @param vector   Pointer to the vector. Must not be NULL.
 * @param capacity Minimum number of elements to reserve space for.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation failed.
 */
ironstruct_status_t ironstruct_vector_reserve(ironstruct_vector_t *vector, size_t capacity);

/**
 * @brief Appends an item to the end of the vector.
 *
 * @param vector Pointer to the vector. Must not be NULL.
 * @param item   Pointer to the item to append. Can be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if the internal buffer could not grow.
 */
ironstruct_status_t ironstruct_vector_push_back(ironstruct_vector_t *vector, void *item);

/**
 * @brief Removes and returns the last element of the vector.
 *
 * Note: Ownership of the popped element is transferred to the caller;
 * the vector's destroy_fn is NOT invoked on the popped element.
 *
 * @param vector   Pointer to the vector. Must not be NULL.
 * @param out_item Pointer to receive the popped item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the vector is empty.
 */
ironstruct_status_t ironstruct_vector_pop_back(ironstruct_vector_t *vector, void **out_item);

/**
 * @brief Inserts an item at the given index, shifting subsequent elements right.
 *
 * @param vector Pointer to the vector. Must not be NULL.
 * @param index  The position at which to insert. Must be <= size.
 * @param item   The item to insert. Can be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if index is out of bounds.
 * @return IRONSTRUCT_ALLOC_FAILURE if the internal buffer could not grow.
 */
ironstruct_status_t ironstruct_vector_insert(ironstruct_vector_t *vector, size_t index, void *item);

/**
 * @brief Removes the element at the given index, shifting subsequent elements left.
 *
 * Note: Ownership of the removed element is transferred to the caller via @p out_item.
 * Pass NULL for @p out_item to discard and invoke destroy_fn instead.
 *
 * @param vector   Pointer to the vector. Must not be NULL.
 * @param index    The index of the element to remove. Must be < size.
 * @param out_item Pointer to receive the removed element, or NULL to destroy it.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if index is out of bounds.
 */
ironstruct_status_t
ironstruct_vector_remove(ironstruct_vector_t *vector, size_t index, void **out_item);

/**
 * @brief Replaces the element at the given index with a new item.
 *
 * If destroy_fn is configured, it is invoked on the old element before replacement.
 *
 * @param vector Pointer to the vector. Must not be NULL.
 * @param index  The index of the element to replace. Must be < size.
 * @param item   The new item. Can be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if index is out of bounds.
 */
ironstruct_status_t ironstruct_vector_set(ironstruct_vector_t *vector, size_t index, void *item);

/**
 * @brief Retrieves the element at the given index without removing it.
 *
 * @param vector   Pointer to the vector. Must not be NULL.
 * @param index    The index of the element to retrieve. Must be < size.
 * @param out_item Pointer to receive the element. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if index is out of bounds.
 */
ironstruct_status_t
ironstruct_vector_get(const ironstruct_vector_t *vector, size_t index, void **out_item);

/**
 * @brief Clears all elements from the vector, invoking destroy_fn on each.
 *
 * @param vector Pointer to the vector. Must not be NULL.
 */
void ironstruct_vector_clear(ironstruct_vector_t *vector);

/**
 * @brief Clones a vector, copying all elements using the configured copy_fn.
 *
 * @param src       Pointer to the source vector. Must not be NULL.
 * @param out_clone Pointer to receive the cloned vector. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ERROR if copy_fn is not configured.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation fails.
 */
ironstruct_status_t ironstruct_vector_clone(const ironstruct_vector_t *src,
                                            ironstruct_vector_t **out_clone);

/**
 * @brief Prints all elements from index 0 to size-1 using the configured show_fn.
 *
 * @param vector Pointer to the vector. Must not be NULL.
 */
void ironstruct_vector_show(const ironstruct_vector_t *vector);

/**
 * @brief Returns the number of elements currently in the vector.
 *
 * @param vector Pointer to the vector. Must not be NULL.
 * @return Number of elements.
 */
size_t ironstruct_vector_size(const ironstruct_vector_t *vector);

/**
 * @brief Returns the current allocated capacity of the vector.
 *
 * @param vector Pointer to the vector. Must not be NULL.
 * @return Current capacity.
 */
size_t ironstruct_vector_capacity(const ironstruct_vector_t *vector);

/**
 * @brief Checks if the vector is empty.
 *
 * @param vector Pointer to the vector. Must not be NULL.
 * @return true if the vector is empty, false otherwise.
 */
bool ironstruct_vector_is_empty(const ironstruct_vector_t *vector);

#endif /* IRONSTRUCT_VECTOR_H */
