/**
 * @file queue.c
 * @brief Implementation of generic single-ended FIFO queue (circular ring buffer).
 */

#include "ironstruct/queue.h"
#include "internal_defs.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>

#define INITIAL_CAPACITY 8

struct ironstruct_queue {
    void **data;
    size_t head;      // index of the front element
    size_t tail;      // index of the next free slot
    size_t size;      // number of elements currently stored
    size_t capacity;  // number of allocated slots
    ironstruct_element_destroy_fn destroy_fn;
    ironstruct_element_copy_fn copy_fn;
    ironstruct_element_show_fn show_fn;
};

// Linearize the circular buffer into a fresh contiguous allocation and grow.
// Elements are laid out starting at index 0 in FIFO order after this call.
static ironstruct_status_t queue_grow(ironstruct_queue_t *queue)
{
    size_t new_capacity = ironstruct_internal_next_pow2(queue->capacity + 1);
    if (new_capacity <= queue->capacity) {
        new_capacity = queue->capacity * 2;
    }

    void **new_data = malloc(new_capacity * sizeof(void *));
    if (new_data == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    // Unwrap the circular buffer into a linear layout
    if (queue->head < queue->tail) {
        // Contiguous: [head ... tail)
        memcpy(new_data, &queue->data[queue->head], queue->size * sizeof(void *));
    } else {
        // Wrapped: [head ... capacity) + [0 ... tail)
        size_t first_part = queue->capacity - queue->head;
        memcpy(new_data, &queue->data[queue->head], first_part * sizeof(void *));
        memcpy(&new_data[first_part], queue->data, queue->tail * sizeof(void *));
    }

    free(queue->data);
    queue->data = new_data;
    queue->head = 0;
    queue->tail = queue->size;
    queue->capacity = new_capacity;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_queue_create(ironstruct_queue_t **out_queue,
                                            ironstruct_element_destroy_fn destroy_fn,
                                            ironstruct_element_copy_fn copy_fn,
                                            ironstruct_element_show_fn show_fn)
{
    if (out_queue == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_queue_t *queue = ironstruct_internal_malloc(sizeof(ironstruct_queue_t));
    if (queue == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    queue->data = ironstruct_internal_malloc(INITIAL_CAPACITY * sizeof(void *));
    if (queue->data == NULL) {
        free(queue);
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    queue->head = 0;
    queue->tail = 0;
    queue->size = 0;
    queue->capacity = INITIAL_CAPACITY;
    queue->destroy_fn = destroy_fn;
    queue->copy_fn = copy_fn;
    queue->show_fn = show_fn;

    *out_queue = queue;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_queue_destroy(ironstruct_queue_t *queue)
{
    if (queue == NULL) {
        return;
    }
    ironstruct_queue_clear(queue);
    free(queue->data);
    free(queue);
}

ironstruct_status_t ironstruct_queue_enqueue(ironstruct_queue_t *queue, void *item)
{
    if (queue == NULL) {
        return IRONSTRUCT_ERROR;
    }

    if (queue->size >= queue->capacity) {
        ironstruct_status_t status = queue_grow(queue);
        if (status != IRONSTRUCT_SUCCESS) {
            return status;
        }
    }

    queue->data[queue->tail] = item;
    queue->tail = (queue->tail + 1) % queue->capacity;
    queue->size++;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_queue_dequeue(ironstruct_queue_t *queue, void **out_item)
{
    if (queue == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (queue->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }

    *out_item = queue->data[queue->head];
    queue->head = (queue->head + 1) % queue->capacity;
    queue->size--;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_queue_peek_front(const ironstruct_queue_t *queue, void **out_item)
{
    if (queue == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (queue->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }
    *out_item = queue->data[queue->head];
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_queue_peek_back(const ironstruct_queue_t *queue, void **out_item)
{
    if (queue == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (queue->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }
    // tail points to the next free slot, so the last element is one step behind
    size_t back_index = (queue->tail == 0) ? queue->capacity - 1 : queue->tail - 1;
    *out_item = queue->data[back_index];
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_queue_clear(ironstruct_queue_t *queue)
{
    if (queue == NULL) {
        return;
    }
    if (queue->destroy_fn != NULL) {
        for (size_t i = 0; i < queue->size; i++) {
            size_t index = (queue->head + i) % queue->capacity;
            queue->destroy_fn(queue->data[index]);
        }
    }
    queue->head = 0;
    queue->tail = 0;
    queue->size = 0;
}

ironstruct_status_t ironstruct_queue_clone(const ironstruct_queue_t *src,
                                           ironstruct_queue_t **out_clone)
{
    if (src == NULL || out_clone == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (src->copy_fn == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_queue_t *clone = NULL;
    ironstruct_status_t status =
        ironstruct_queue_create(&clone, src->destroy_fn, src->copy_fn, src->show_fn);
    if (status != IRONSTRUCT_SUCCESS) {
        return status;
    }

    // Enqueue copies in FIFO order (front to back)
    for (size_t i = 0; i < src->size; i++) {
        size_t index = (src->head + i) % src->capacity;
        void *copied_element = NULL;
        status = src->copy_fn(src->data[index], &copied_element);
        if (status != IRONSTRUCT_SUCCESS) {
            ironstruct_queue_destroy(clone);
            return status;
        }
        status = ironstruct_queue_enqueue(clone, copied_element);
        if (status != IRONSTRUCT_SUCCESS) {
            src->destroy_fn ? src->destroy_fn(copied_element) : (void)0;
            ironstruct_queue_destroy(clone);
            return status;
        }
    }

    *out_clone = clone;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_queue_show(const ironstruct_queue_t *queue)
{
    if (queue == NULL || queue->show_fn == NULL) {
        return;
    }
    for (size_t i = 0; i < queue->size; i++) {
        size_t index = (queue->head + i) % queue->capacity;
        queue->show_fn(queue->data[index]);
    }
}

size_t ironstruct_queue_size(const ironstruct_queue_t *queue)
{
    if (queue == NULL) {
        return 0;
    }
    return queue->size;
}

bool ironstruct_queue_is_empty(const ironstruct_queue_t *queue)
{
    if (queue == NULL) {
        return true;
    }
    return queue->size == 0;
}
