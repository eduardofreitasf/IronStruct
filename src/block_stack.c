/**
 * @file block_stack.c
 * @brief Implementation of generic block/chained stack.
 */

#include "ironstruct/block_stack.h"
#include "internal_defs.h"
#include "utils.h"
#include <stdlib.h>

typedef struct block_node block_node_t;

struct block_node {
    void **elements;
    size_t count;
    block_node_t *prev;
};

struct ironstruct_block_stack {
    block_node_t *top_block;
    size_t block_capacity;
    size_t total_size;
    ironstruct_element_destroy_fn destroy_fn;
    ironstruct_element_copy_fn copy_fn;
    ironstruct_element_show_fn show_fn;
};

ironstruct_status_t ironstruct_block_stack_create(ironstruct_block_stack_t **out_stack,
                                                  size_t block_capacity,
                                                  ironstruct_element_destroy_fn destroy_fn,
                                                  ironstruct_element_copy_fn copy_fn,
                                                  ironstruct_element_show_fn show_fn)
{
    if (out_stack == NULL) {
        return IRONSTRUCT_ERROR;
    }

    if (block_capacity == 0) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_block_stack_t *stack = ironstruct_internal_malloc(sizeof(ironstruct_block_stack_t));
    if (stack == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    stack->top_block = NULL;
    stack->block_capacity = block_capacity;
    stack->total_size = 0;
    stack->destroy_fn = destroy_fn;
    stack->copy_fn = copy_fn;
    stack->show_fn = show_fn;

    *out_stack = stack;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_block_stack_destroy(ironstruct_block_stack_t *stack)
{
    if (stack == NULL) {
        return;
    }

    ironstruct_block_stack_clear(stack);
    free(stack);
}

ironstruct_status_t ironstruct_block_stack_push(ironstruct_block_stack_t *stack, void *item)
{
    if (stack == NULL) {
        return IRONSTRUCT_ERROR;
    }

    if (stack->top_block == NULL || stack->top_block->count >= stack->block_capacity) {
        block_node_t *new_node = ironstruct_internal_malloc(sizeof(block_node_t));
        if (new_node == NULL) {
            return IRONSTRUCT_ALLOC_FAILURE;
        }

        new_node->elements = ironstruct_internal_malloc(stack->block_capacity * sizeof(void *));
        if (new_node->elements == NULL) {
            free(new_node);
            return IRONSTRUCT_ALLOC_FAILURE;
        }

        new_node->count = 0;
        new_node->prev = stack->top_block;
        stack->top_block = new_node;
    }

    stack->top_block->elements[stack->top_block->count] = item;
    stack->top_block->count++;
    stack->total_size++;

    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_block_stack_pop(ironstruct_block_stack_t *stack, void **out_item)
{
    if (stack == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }

    if (stack->total_size == 0 || stack->top_block == NULL) {
        return IRONSTRUCT_NOT_FOUND;
    }

    stack->top_block->count--;
    *out_item = stack->top_block->elements[stack->top_block->count];
    stack->total_size--;

    if (stack->top_block->count == 0) {
        block_node_t *old_block = stack->top_block;
        stack->top_block = old_block->prev;
        free(old_block->elements);
        free(old_block);
    }

    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_block_stack_peek(const ironstruct_block_stack_t *stack,
                                                void **out_item)
{
    if (stack == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }

    if (stack->total_size == 0 || stack->top_block == NULL) {
        return IRONSTRUCT_NOT_FOUND;
    }

    *out_item = stack->top_block->elements[stack->top_block->count - 1];
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_block_stack_clear(ironstruct_block_stack_t *stack)
{
    if (stack == NULL) {
        return;
    }

    block_node_t *curr = stack->top_block;
    while (curr != NULL) {
        block_node_t *next_block = curr->prev;
        if (stack->destroy_fn != NULL) {
            for (size_t i = 0; i < curr->count; i++) {
                stack->destroy_fn(curr->elements[i]);
            }
        }
        free(curr->elements);
        free(curr);
        curr = next_block;
    }

    stack->top_block = NULL;
    stack->total_size = 0;
}

ironstruct_status_t ironstruct_block_stack_clone(const ironstruct_block_stack_t *src,
                                                 ironstruct_block_stack_t **out_clone)
{
    if (src == NULL || out_clone == NULL) {
        return IRONSTRUCT_ERROR;
    }

    if (src->copy_fn == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_block_stack_t *clone = NULL;
    ironstruct_status_t status = ironstruct_block_stack_create(
        &clone, src->block_capacity, src->destroy_fn, src->copy_fn, src->show_fn);
    if (status != IRONSTRUCT_SUCCESS) {
        return status;
    }

    // Count blocks in source stack
    size_t block_count = 0;
    block_node_t *curr = src->top_block;
    while (curr != NULL) {
        block_count++;
        curr = curr->prev;
    }

    if (block_count == 0) {
        *out_clone = clone;
        return IRONSTRUCT_SUCCESS;
    }

    // Allocate array to hold block pointers for bottom-to-top traversal
    block_node_t **blocks = malloc(block_count * sizeof(block_node_t *));
    if (blocks == NULL) {
        ironstruct_block_stack_destroy(clone);
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    curr = src->top_block;
    for (size_t i = 0; i < block_count; i++) {
        blocks[block_count - 1 - i] = curr;
        curr = curr->prev;
    }

    // Recreate each block in the clone
    for (size_t i = 0; i < block_count; i++) {
        block_node_t *src_node = blocks[i];
        block_node_t *new_node = malloc(sizeof(block_node_t));
        if (new_node == NULL) {
            free(blocks);
            ironstruct_block_stack_destroy(clone);
            return IRONSTRUCT_ALLOC_FAILURE;
        }

        new_node->elements = malloc(src->block_capacity * sizeof(void *));
        if (new_node->elements == NULL) {
            free(new_node);
            free(blocks);
            ironstruct_block_stack_destroy(clone);
            return IRONSTRUCT_ALLOC_FAILURE;
        }

        new_node->count = 0;
        new_node->prev = clone->top_block;
        clone->top_block = new_node;

        // Copy elements
        for (size_t j = 0; j < src_node->count; j++) {
            void *copied_element = NULL;
            status = src->copy_fn(src_node->elements[j], &copied_element);
            if (status != IRONSTRUCT_SUCCESS) {
                free(blocks);
                ironstruct_block_stack_destroy(clone);
                return status;
            }
            new_node->elements[j] = copied_element;
            new_node->count++;
            clone->total_size++;
        }
    }

    free(blocks);
    *out_clone = clone;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_block_stack_show(const ironstruct_block_stack_t *stack)
{
    if (stack == NULL || stack->show_fn == NULL) {
        return;
    }

    // Count blocks in stack
    size_t block_count = 0;
    block_node_t *curr = stack->top_block;
    while (curr != NULL) {
        block_count++;
        curr = curr->prev;
    }

    if (block_count == 0) {
        return;
    }

    // Allocate array to hold block pointers for bottom-to-top show traversal
    block_node_t **blocks = malloc(block_count * sizeof(block_node_t *));
    if (blocks == NULL) {
        return;
    }

    curr = stack->top_block;
    for (size_t i = 0; i < block_count; i++) {
        blocks[block_count - 1 - i] = curr;
        curr = curr->prev;
    }

    // Print elements from bottom-to-top
    for (size_t i = 0; i < block_count; i++) {
        block_node_t *node = blocks[i];
        for (size_t j = 0; j < node->count; j++) {
            stack->show_fn(node->elements[j]);
        }
    }

    free(blocks);
}

size_t ironstruct_block_stack_size(const ironstruct_block_stack_t *stack)
{
    if (stack == NULL) {
        return 0;
    }
    return stack->total_size;
}

bool ironstruct_block_stack_is_empty(const ironstruct_block_stack_t *stack)
{
    if (stack == NULL) {
        return true;
    }
    return stack->total_size == 0;
}
