/**
 * @file stack.c
 * @brief Implementation of generic dynamic-array stack.
 */

#include "ironstruct/stack.h"
#include "internal_defs.h"
#include "utils.h"
#include <stdlib.h>

#define INITIAL_CAPACITY 8

struct ironstruct_stack {
    void **data;
    size_t capacity;
    size_t size;
    ironstruct_element_destroy_fn destroy_fn;
    ironstruct_element_copy_fn copy_fn;
    ironstruct_element_show_fn show_fn;
};

ironstruct_status_t ironstruct_stack_create(ironstruct_stack_t **out_stack,
                                            ironstruct_element_destroy_fn destroy_fn,
                                            ironstruct_element_copy_fn copy_fn,
                                            ironstruct_element_show_fn show_fn)
{
    if (out_stack == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_stack_t *stack = ironstruct_internal_malloc(sizeof(ironstruct_stack_t));
    if (stack == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    stack->data = ironstruct_internal_malloc(INITIAL_CAPACITY * sizeof(void *));
    if (stack->data == NULL) {
        free(stack);
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    stack->capacity = INITIAL_CAPACITY;
    stack->size = 0;
    stack->destroy_fn = destroy_fn;
    stack->copy_fn = copy_fn;
    stack->show_fn = show_fn;

    *out_stack = stack;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_stack_destroy(ironstruct_stack_t *stack)
{
    if (stack == NULL) {
        return;
    }

    ironstruct_stack_clear(stack);
    free(stack->data);
    free(stack);
}

ironstruct_status_t ironstruct_stack_push(ironstruct_stack_t *stack, void *item)
{
    if (stack == NULL) {
        return IRONSTRUCT_ERROR;
    }

    if (stack->size >= stack->capacity) {
        size_t new_capacity = stack->capacity * 2;
        void **new_data = realloc(stack->data, new_capacity * sizeof(void *));
        if (new_data == NULL) {
            return IRONSTRUCT_ALLOC_FAILURE;
        }
        stack->data = new_data;
        stack->capacity = new_capacity;
    }

    stack->data[stack->size] = item;
    stack->size++;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_stack_pop(ironstruct_stack_t *stack, void **out_item)
{
    if (stack == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }

    if (stack->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }

    stack->size--;
    *out_item = stack->data[stack->size];
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_stack_peek(const ironstruct_stack_t *stack, void **out_item)
{
    if (stack == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }

    if (stack->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }

    *out_item = stack->data[stack->size - 1];
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_stack_clear(ironstruct_stack_t *stack)
{
    if (stack == NULL) {
        return;
    }

    if (stack->destroy_fn != NULL) {
        for (size_t i = 0; i < stack->size; i++) {
            stack->destroy_fn(stack->data[i]);
        }
    }
    stack->size = 0;
}

ironstruct_status_t ironstruct_stack_clone(const ironstruct_stack_t *src,
                                           ironstruct_stack_t **out_clone)
{
    if (src == NULL || out_clone == NULL) {
        return IRONSTRUCT_ERROR;
    }

    if (src->copy_fn == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_stack_t *clone = NULL;
    ironstruct_status_t status =
        ironstruct_stack_create(&clone, src->destroy_fn, src->copy_fn, src->show_fn);
    if (status != IRONSTRUCT_SUCCESS) {
        return status;
    }

    // Allocate sufficient capacity in the clone upfront
    if (src->capacity > clone->capacity) {
        void **new_data = realloc(clone->data, src->capacity * sizeof(void *));
        if (new_data == NULL) {
            ironstruct_stack_destroy(clone);
            return IRONSTRUCT_ALLOC_FAILURE;
        }
        clone->data = new_data;
        clone->capacity = src->capacity;
    }

    // Copy each element using copy_fn
    for (size_t i = 0; i < src->size; i++) {
        void *copied_element = NULL;
        status = src->copy_fn(src->data[i], &copied_element);
        if (status != IRONSTRUCT_SUCCESS) {
            ironstruct_stack_destroy(clone);
            return status;
        }
        clone->data[i] = copied_element;
        clone->size++;
    }

    *out_clone = clone;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_stack_show(const ironstruct_stack_t *stack)
{
    if (stack == NULL || stack->show_fn == NULL) {
        return;
    }

    for (size_t i = 0; i < stack->size; i++) {
        stack->show_fn(stack->data[i]);
    }
}

size_t ironstruct_stack_size(const ironstruct_stack_t *stack)
{
    if (stack == NULL) {
        return 0;
    }
    return stack->size;
}

bool ironstruct_stack_is_empty(const ironstruct_stack_t *stack)
{
    if (stack == NULL) {
        return true;
    }
    return stack->size == 0;
}
