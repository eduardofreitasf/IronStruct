/**
 * @file cdeque.c
 * @brief Implementation of generic circular double-ended queue (circular doubly linked list).
 *
 * Uses a permanently allocated sentinel head node. The list is always circular:
 *   head->next points to the front element (or head itself when empty).
 *   head->prev points to the back element (or head itself when empty).
 *
 * All push and pop operations reduce to the same 4-pointer splice pattern,
 * with no special cases for empty or single-element deques.
 */

#include "ironstruct/cdeque.h"
#include "internal_defs.h"
#include "utils.h"
#include <stdlib.h>

typedef struct deque_node deque_node_t;

struct deque_node {
    void *element;
    deque_node_t *next;
    deque_node_t *prev;
};

struct ironstruct_cdeque {
    deque_node_t head;  // sentinel — never holds user data
    size_t size;
    ironstruct_element_destroy_fn destroy_fn;
    ironstruct_element_copy_fn copy_fn;
    ironstruct_element_show_fn show_fn;
};

// Allocate a new node holding the given element.
static deque_node_t *node_create(void *element)
{
    deque_node_t *node = malloc(sizeof(deque_node_t));
    if (node == NULL) {
        return NULL;
    }
    node->element = element;
    node->next = NULL;
    node->prev = NULL;
    return node;
}

// Splice new_node in between left and right.
static void node_splice_between(deque_node_t *left, deque_node_t *new_node, deque_node_t *right)
{
    new_node->prev = left;
    new_node->next = right;
    left->next = new_node;
    right->prev = new_node;
}

// Unlink and free a node, returning its element.
static void *node_unlink_and_free(deque_node_t *node)
{
    node->prev->next = node->next;
    node->next->prev = node->prev;
    void *element = node->element;
    free(node);
    return element;
}

ironstruct_status_t ironstruct_cdeque_create(ironstruct_cdeque_t **out_deque,
                                             ironstruct_element_destroy_fn destroy_fn,
                                             ironstruct_element_copy_fn copy_fn,
                                             ironstruct_element_show_fn show_fn)
{
    if (out_deque == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_cdeque_t *deque = malloc(sizeof(ironstruct_cdeque_t));
    if (deque == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    // Sentinel points to itself — the empty circular list
    deque->head.element = NULL;
    deque->head.next = &deque->head;
    deque->head.prev = &deque->head;
    deque->size = 0;
    deque->destroy_fn = destroy_fn;
    deque->copy_fn = copy_fn;
    deque->show_fn = show_fn;

    *out_deque = deque;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_cdeque_destroy(ironstruct_cdeque_t *deque)
{
    if (deque == NULL) {
        return;
    }
    ironstruct_cdeque_clear(deque);
    free(deque);
}

ironstruct_status_t ironstruct_cdeque_push_front(ironstruct_cdeque_t *deque, void *item)
{
    if (deque == NULL) {
        return IRONSTRUCT_ERROR;
    }

    deque_node_t *new_node = node_create(item);
    if (new_node == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    // Insert between sentinel and current front
    node_splice_between(&deque->head, new_node, deque->head.next);
    deque->size++;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_cdeque_push_back(ironstruct_cdeque_t *deque, void *item)
{
    if (deque == NULL) {
        return IRONSTRUCT_ERROR;
    }

    deque_node_t *new_node = node_create(item);
    if (new_node == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    // Insert between current back and sentinel
    node_splice_between(deque->head.prev, new_node, &deque->head);
    deque->size++;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_cdeque_pop_front(ironstruct_cdeque_t *deque, void **out_item)
{
    if (deque == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (deque->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }

    *out_item = node_unlink_and_free(deque->head.next);
    deque->size--;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_cdeque_pop_back(ironstruct_cdeque_t *deque, void **out_item)
{
    if (deque == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (deque->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }

    *out_item = node_unlink_and_free(deque->head.prev);
    deque->size--;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_cdeque_peek_front(const ironstruct_cdeque_t *deque, void **out_item)
{
    if (deque == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (deque->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }
    *out_item = deque->head.next->element;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_cdeque_peek_back(const ironstruct_cdeque_t *deque, void **out_item)
{
    if (deque == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (deque->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }
    *out_item = deque->head.prev->element;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_cdeque_clear(ironstruct_cdeque_t *deque)
{
    if (deque == NULL) {
        return;
    }

    deque_node_t *curr = deque->head.next;
    while (curr != &deque->head) {
        deque_node_t *next = curr->next;
        if (deque->destroy_fn != NULL) {
            deque->destroy_fn(curr->element);
        }
        free(curr);
        curr = next;
    }

    // Reset sentinel to empty state
    deque->head.next = &deque->head;
    deque->head.prev = &deque->head;
    deque->size = 0;
}

ironstruct_status_t ironstruct_cdeque_clone(const ironstruct_cdeque_t *src,
                                            ironstruct_cdeque_t **out_clone)
{
    if (src == NULL || out_clone == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (src->copy_fn == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_cdeque_t *clone = NULL;
    ironstruct_status_t status =
        ironstruct_cdeque_create(&clone, src->destroy_fn, src->copy_fn, src->show_fn);
    if (status != IRONSTRUCT_SUCCESS) {
        return status;
    }

    // Traverse front to back and push_back each copied element
    const deque_node_t *curr = src->head.next;
    while (curr != &src->head) {
        void *copied_element = NULL;
        status = src->copy_fn(curr->element, &copied_element);
        if (status != IRONSTRUCT_SUCCESS) {
            ironstruct_cdeque_destroy(clone);
            return status;
        }
        status = ironstruct_cdeque_push_back(clone, copied_element);
        if (status != IRONSTRUCT_SUCCESS) {
            if (src->destroy_fn != NULL) {
                src->destroy_fn(copied_element);
            }
            ironstruct_cdeque_destroy(clone);
            return status;
        }
        curr = curr->next;
    }

    *out_clone = clone;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_cdeque_show(const ironstruct_cdeque_t *deque)
{
    if (deque == NULL || deque->show_fn == NULL) {
        return;
    }
    const deque_node_t *curr = deque->head.next;
    while (curr != &deque->head) {
        deque->show_fn(curr->element);
        curr = curr->next;
    }
}

size_t ironstruct_cdeque_size(const ironstruct_cdeque_t *deque)
{
    if (deque == NULL) {
        return 0;
    }
    return deque->size;
}

bool ironstruct_cdeque_is_empty(const ironstruct_cdeque_t *deque)
{
    if (deque == NULL) {
        return true;
    }
    return deque->size == 0;
}
