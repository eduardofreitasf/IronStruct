/**
 * @file stack.h
 * @brief Public API for generic stack.
 */

#ifndef IRONSTRUCT_STACK_H
#define IRONSTRUCT_STACK_H

#include "ironstruct/common_defs.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Opaque pointer to the stack structure.
 */
typedef struct ironstruct_stack ironstruct_stack_t;

/**
 * @brief Creates a new dynamically allocated stack.
 *
 * @param out_stack  Pointer to receive the created stack. Must not be NULL.
 * @param destroy_fn Function pointer to destroy elements when stack is cleared or destroyed, or
 * NULL.
 * @param copy_fn    Function pointer to copy elements when cloning the stack, or NULL.
 * @param show_fn    Function pointer to show elements, or NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation failed.
 */
ironstruct_status_t ironstruct_stack_create(ironstruct_stack_t **out_stack,
                                            ironstruct_element_destroy_fn destroy_fn,
                                            ironstruct_element_copy_fn copy_fn,
                                            ironstruct_element_show_fn show_fn);

/**
 * @brief Destroys the stack, freeing all internally allocated memory and
 * invoking the destroy_fn on all remaining elements.
 *
 * @param stack Pointer to the stack to destroy.
 */
void ironstruct_stack_destroy(ironstruct_stack_t *stack);

/**
 * @brief Pushes a generic item onto the stack.
 *
 * @param stack Pointer to the stack. Must not be NULL.
 * @param item  Pointer to the item to push. Can be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if the stack could not grow.
 */
ironstruct_status_t ironstruct_stack_push(ironstruct_stack_t *stack, void *item);

/**
 * @brief Pops the top item off the stack.
 *
 * Note: Popping transfers ownership of the popped element to the caller;
 * the stack's destroy_fn is NOT invoked on the popped element.
 *
 * @param stack    Pointer to the stack. Must not be NULL.
 * @param out_item Pointer to receive the popped item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the stack is empty.
 */
ironstruct_status_t ironstruct_stack_pop(ironstruct_stack_t *stack, void **out_item);

/**
 * @brief Peeks at the top item of the stack without removing it.
 *
 * @param stack    Pointer to the stack. Must not be NULL.
 * @param out_item Pointer to receive the peeked item. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_NOT_FOUND if the stack is empty.
 */
ironstruct_status_t ironstruct_stack_peek(const ironstruct_stack_t *stack, void **out_item);

/**
 * @brief Clears all elements from the stack, invoking the destroy_fn on each.
 *
 * @param stack Pointer to the stack. Must not be NULL.
 */
void ironstruct_stack_clear(ironstruct_stack_t *stack);

/**
 * @brief Clones a stack, copying all elements using the configured copy_fn.
 *
 * @param src       Pointer to the source stack. Must not be NULL.
 * @param out_clone Pointer to receive the cloned stack. Must not be NULL.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ERROR if copy_fn is not configured.
 * @return IRONSTRUCT_ALLOC_FAILURE if memory allocation fails.
 */
ironstruct_status_t ironstruct_stack_clone(const ironstruct_stack_t *src,
                                           ironstruct_stack_t **out_clone);

/**
 * @brief Prints the stack from bottom to top using the configured show_fn.
 *
 * @param stack Pointer to the stack. Must not be NULL.
 */
void ironstruct_stack_show(const ironstruct_stack_t *stack);

/**
 * @brief Returns the number of elements in the stack.
 *
 * @param stack Pointer to the stack. Must not be NULL.
 * @return Number of elements in the stack.
 */
size_t ironstruct_stack_size(const ironstruct_stack_t *stack);

/**
 * @brief Checks if the stack is empty.
 *
 * @param stack Pointer to the stack. Must not be NULL.
 * @return true if the stack is empty, false otherwise.
 */
bool ironstruct_stack_is_empty(const ironstruct_stack_t *stack);

#endif /* IRONSTRUCT_STACK_H */
