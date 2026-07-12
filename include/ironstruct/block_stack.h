/**
 * @file block_stack.h
 * @brief Public API for generic block/chained stack.
 */

#ifndef IRONSTRUCT_BLOCK_STACK_H
#define IRONSTRUCT_BLOCK_STACK_H

#include "ironstruct/common_defs.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Opaque pointer to the block stack structure.
 */
typedef struct ironstruct_block_stack ironstruct_block_stack_t;

/**
 * @brief Creates a new dynamically allocated block stack.
 *
 * @param out_stack      Pointer to receive the created stack. Must not be NULL.
 * @param block_capacity The capacity of the array inside each block. Must be > 0.
 * @param destroy_fn     Function pointer to destroy elements when stack is cleared or destroyed, or
 * NULL.
 * @param copy_fn        Function pointer to copy elements when cloning the stack, or NULL.
 * @param show_fn        Function pointer to show elements, or NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ERROR if block_capacity is 0.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation failed.
 */
ironstruct_status_t ironstruct_block_stack_create(ironstruct_block_stack_t **out_stack,
                                                  size_t block_capacity,
                                                  ironstruct_element_destroy_fn destroy_fn,
                                                  ironstruct_element_copy_fn copy_fn,
                                                  ironstruct_element_show_fn show_fn);

/**
 * @brief Destroys the block stack, freeing all internally allocated memory and
 * invoking the destroy_fn on all remaining elements.
 *
 * @param stack Pointer to the stack to destroy.
 */
void ironstruct_block_stack_destroy(ironstruct_block_stack_t *stack);

/**
 * @brief Pushes a generic item onto the block stack.
 *
 * @param stack Pointer to the stack. Must not be NULL.
 * @param item  Pointer to the item to push. Can be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if a new block could not be allocated.
 */
ironstruct_status_t ironstruct_block_stack_push(ironstruct_block_stack_t *stack, void *item);

/**
 * @brief Pops the top item off the block stack.
 *
 * Note: Popping transfers ownership of the popped element to the caller;
 * the stack's destroy_fn is NOT invoked on the popped element.
 *
 * @param stack    Pointer to the stack. Must not be NULL.
 * @param out_item Pointer to receive the popped item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the stack is empty.
 */
ironstruct_status_t ironstruct_block_stack_pop(ironstruct_block_stack_t *stack, void **out_item);

/**
 * @brief Peeks at the top item of the block stack without removing it.
 *
 * @param stack    Pointer to the stack. Must not be NULL.
 * @param out_item Pointer to receive the peeked item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the stack is empty.
 */
ironstruct_status_t ironstruct_block_stack_peek(const ironstruct_block_stack_t *stack,
                                                void **out_item);

/**
 * @brief Clears all elements from the block stack, invoking the destroy_fn on each.
 *
 * @param stack Pointer to the stack. Must not be NULL.
 */
void ironstruct_block_stack_clear(ironstruct_block_stack_t *stack);

/**
 * @brief Clones a block stack, copying all elements using the configured copy_fn.
 *
 * @param src       Pointer to the source stack. Must not be NULL.
 * @param out_clone Pointer to receive the cloned stack. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ERROR if copy_fn is not configured.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation fails.
 */
ironstruct_status_t ironstruct_block_stack_clone(const ironstruct_block_stack_t *src,
                                                 ironstruct_block_stack_t **out_clone);

/**
 * @brief Prints the block stack from bottom to top using the configured show_fn.
 *
 * @param stack Pointer to the stack. Must not be NULL.
 */
void ironstruct_block_stack_show(const ironstruct_block_stack_t *stack);

/**
 * @brief Returns the total number of elements in the block stack.
 *
 * @param stack Pointer to the stack. Must not be NULL.
 * @return Total number of elements.
 */
size_t ironstruct_block_stack_size(const ironstruct_block_stack_t *stack);

/**
 * @brief Checks if the block stack is empty.
 *
 * @param stack Pointer to the stack. Must not be NULL.
 * @return true if empty, false otherwise.
 */
bool ironstruct_block_stack_is_empty(const ironstruct_block_stack_t *stack);

#endif /* IRONSTRUCT_BLOCK_STACK_H */
