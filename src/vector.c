/**
 * @file vector.c
 * @brief Implementation of generic dynamic array vector.
 */

#include "ironstruct/vector.h"
#include "internal_defs.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>

#define INITIAL_CAPACITY 8

struct ironstruct_vector {
    void **data;
    size_t size;
    size_t capacity;
    ironstruct_element_destroy_fn destroy_fn;
    ironstruct_element_copy_fn copy_fn;
    ironstruct_element_show_fn show_fn;
};

// Grow the internal buffer to at least `min_capacity`, rounding up to the next
// power of two to amortize future allocations.
static ironstruct_status_t vector_grow(ironstruct_vector_t *vector, size_t min_capacity)
{
    size_t new_capacity = ironstruct_internal_next_pow2(min_capacity);
    if (new_capacity < min_capacity) {
        new_capacity = min_capacity;
    }
    void **new_data = realloc(vector->data, new_capacity * sizeof(void *));
    if (new_data == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }
    vector->data = new_data;
    vector->capacity = new_capacity;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_vector_create(ironstruct_vector_t **out_vector,
                                             ironstruct_element_destroy_fn destroy_fn,
                                             ironstruct_element_copy_fn copy_fn,
                                             ironstruct_element_show_fn show_fn)
{
    if (out_vector == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_vector_t *vector = ironstruct_internal_malloc(sizeof(ironstruct_vector_t));
    if (vector == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    vector->data = ironstruct_internal_malloc(INITIAL_CAPACITY * sizeof(void *));
    if (vector->data == NULL) {
        free(vector);
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    vector->size = 0;
    vector->capacity = INITIAL_CAPACITY;
    vector->destroy_fn = destroy_fn;
    vector->copy_fn = copy_fn;
    vector->show_fn = show_fn;

    *out_vector = vector;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_vector_destroy(ironstruct_vector_t *vector)
{
    if (vector == NULL) {
        return;
    }
    ironstruct_vector_clear(vector);
    free(vector->data);
    free(vector);
}

ironstruct_status_t ironstruct_vector_reserve(ironstruct_vector_t *vector, size_t capacity)
{
    if (vector == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (capacity <= vector->capacity) {
        return IRONSTRUCT_SUCCESS;
    }
    return vector_grow(vector, capacity);
}

ironstruct_status_t ironstruct_vector_push_back(ironstruct_vector_t *vector, void *item)
{
    if (vector == NULL) {
        return IRONSTRUCT_ERROR;
    }

    if (vector->size >= vector->capacity) {
        ironstruct_status_t status = vector_grow(vector, vector->capacity + 1);
        if (status != IRONSTRUCT_SUCCESS) {
            return status;
        }
    }

    vector->data[vector->size] = item;
    vector->size++;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_vector_pop_back(ironstruct_vector_t *vector, void **out_item)
{
    if (vector == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (vector->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }
    vector->size--;
    *out_item = vector->data[vector->size];
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_vector_insert(ironstruct_vector_t *vector, size_t index, void *item)
{
    if (vector == NULL) {
        return IRONSTRUCT_ERROR;
    }
    // index == size is valid: equivalent to push_back
    if (index > vector->size) {
        return IRONSTRUCT_NOT_FOUND;
    }

    if (vector->size >= vector->capacity) {
        ironstruct_status_t status = vector_grow(vector, vector->capacity + 1);
        if (status != IRONSTRUCT_SUCCESS) {
            return status;
        }
    }

    // Shift elements right to make room at index
    size_t elements_to_move = vector->size - index;
    if (elements_to_move > 0) {
        memmove(&vector->data[index + 1], &vector->data[index], elements_to_move * sizeof(void *));
    }

    vector->data[index] = item;
    vector->size++;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t
ironstruct_vector_remove(ironstruct_vector_t *vector, size_t index, void **out_item)
{
    if (vector == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (index >= vector->size) {
        return IRONSTRUCT_NOT_FOUND;
    }

    void *old_element = vector->data[index];

    // Shift elements left to fill the gap
    size_t elements_to_move = vector->size - index - 1;
    if (elements_to_move > 0) {
        memmove(&vector->data[index], &vector->data[index + 1], elements_to_move * sizeof(void *));
    }
    vector->size--;

    if (out_item != NULL) {
        // Transfer ownership to the caller
        *out_item = old_element;
    } else if (vector->destroy_fn != NULL) {
        // Caller passed NULL out_item: destroy the element
        vector->destroy_fn(old_element);
    }

    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_vector_set(ironstruct_vector_t *vector, size_t index, void *item)
{
    if (vector == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (index >= vector->size) {
        return IRONSTRUCT_NOT_FOUND;
    }

    if (vector->destroy_fn != NULL) {
        vector->destroy_fn(vector->data[index]);
    }
    vector->data[index] = item;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t
ironstruct_vector_get(const ironstruct_vector_t *vector, size_t index, void **out_item)
{
    if (vector == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (index >= vector->size) {
        return IRONSTRUCT_NOT_FOUND;
    }
    *out_item = vector->data[index];
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_vector_clear(ironstruct_vector_t *vector)
{
    if (vector == NULL) {
        return;
    }
    if (vector->destroy_fn != NULL) {
        for (size_t i = 0; i < vector->size; i++) {
            vector->destroy_fn(vector->data[i]);
        }
    }
    vector->size = 0;
}

ironstruct_status_t ironstruct_vector_clone(const ironstruct_vector_t *src,
                                            ironstruct_vector_t **out_clone)
{
    if (src == NULL || out_clone == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (src->copy_fn == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_vector_t *clone = NULL;
    ironstruct_status_t status =
        ironstruct_vector_create(&clone, src->destroy_fn, src->copy_fn, src->show_fn);
    if (status != IRONSTRUCT_SUCCESS) {
        return status;
    }

    // Reserve capacity upfront to avoid repeated reallocations
    if (src->size > 0) {
        status = ironstruct_vector_reserve(clone, src->size);
        if (status != IRONSTRUCT_SUCCESS) {
            ironstruct_vector_destroy(clone);
            return status;
        }
    }

    for (size_t i = 0; i < src->size; i++) {
        void *copied_element = NULL;
        status = src->copy_fn(src->data[i], &copied_element);
        if (status != IRONSTRUCT_SUCCESS) {
            ironstruct_vector_destroy(clone);
            return status;
        }
        clone->data[i] = copied_element;
        clone->size++;
    }

    *out_clone = clone;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_vector_show(const ironstruct_vector_t *vector)
{
    if (vector == NULL || vector->show_fn == NULL) {
        return;
    }
    for (size_t i = 0; i < vector->size; i++) {
        vector->show_fn(vector->data[i]);
    }
}

size_t ironstruct_vector_size(const ironstruct_vector_t *vector)
{
    if (vector == NULL) {
        return 0;
    }
    return vector->size;
}

size_t ironstruct_vector_capacity(const ironstruct_vector_t *vector)
{
    if (vector == NULL) {
        return 0;
    }
    return vector->capacity;
}

bool ironstruct_vector_is_empty(const ironstruct_vector_t *vector)
{
    if (vector == NULL) {
        return true;
    }
    return vector->size == 0;
}
