/**
 * @file slist.c
 * @brief Implementation of generic singly linked list.
 */

#include "ironstruct/slist.h"
#include "internal_defs.h"
#include "utils.h"
#include <stdlib.h>

typedef struct slist_node slist_node_t;

struct slist_node {
    void *element;
    slist_node_t *next;
};

struct ironstruct_slist {
    slist_node_t *head;
    slist_node_t *tail;
    size_t size;
    ironstruct_element_destroy_fn destroy_fn;
    ironstruct_element_copy_fn copy_fn;
    ironstruct_element_show_fn show_fn;
};

// Allocate a new node holding the given element.
static slist_node_t *node_create(void *element)
{
    slist_node_t *node = malloc(sizeof(slist_node_t));
    if (node == NULL) {
        return NULL;
    }
    node->element = element;
    node->next = NULL;
    return node;
}

ironstruct_status_t ironstruct_slist_create(ironstruct_slist_t **out_list,
                                            ironstruct_element_destroy_fn destroy_fn,
                                            ironstruct_element_copy_fn copy_fn,
                                            ironstruct_element_show_fn show_fn)
{
    if (out_list == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_slist_t *list = malloc(sizeof(ironstruct_slist_t));
    if (list == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
    list->destroy_fn = destroy_fn;
    list->copy_fn = copy_fn;
    list->show_fn = show_fn;

    *out_list = list;
    return IRONSTRUCT_SUCCESS;
}

void ironstruct_slist_destroy(ironstruct_slist_t *list)
{
    if (list == NULL) {
        return;
    }
    ironstruct_slist_clear(list);
    free(list);
}

void ironstruct_slist_clear(ironstruct_slist_t *list)
{
    if (list == NULL) {
        return;
    }

    slist_node_t *curr = list->head;
    while (curr != NULL) {
        slist_node_t *next = curr->next;
        if (list->destroy_fn != NULL) {
            list->destroy_fn(curr->element);
        }
        free(curr);
        curr = next;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

ironstruct_status_t ironstruct_slist_clone(const ironstruct_slist_t *src,
                                           ironstruct_slist_t **out_clone)
{
    if (src == NULL || out_clone == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (src->copy_fn == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_slist_t *clone = NULL;
    ironstruct_status_t status =
        ironstruct_slist_create(&clone, src->destroy_fn, src->copy_fn, src->show_fn);
    if (status != IRONSTRUCT_SUCCESS) {
        return status;
    }

    slist_node_t *curr = src->head;
    while (curr != NULL) {
        void *copied_element = NULL;
        status = src->copy_fn(curr->element, &copied_element);
        if (status != IRONSTRUCT_SUCCESS) {
            ironstruct_slist_destroy(clone);
            return status;
        }

        status = ironstruct_slist_push_back(clone, copied_element);
        if (status != IRONSTRUCT_SUCCESS) {
            if (src->destroy_fn != NULL) {
                src->destroy_fn(copied_element);
            }
            ironstruct_slist_destroy(clone);
            return status;
        }
        curr = curr->next;
    }

    *out_clone = clone;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_slist_push_front(ironstruct_slist_t *list, void *item)
{
    if (list == NULL) {
        return IRONSTRUCT_ERROR;
    }

    slist_node_t *new_node = node_create(item);
    if (new_node == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    new_node->next = list->head;
    list->head = new_node;
    if (list->size == 0) {
        list->tail = new_node;
    }
    list->size++;

    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_slist_push_back(ironstruct_slist_t *list, void *item)
{
    if (list == NULL) {
        return IRONSTRUCT_ERROR;
    }

    slist_node_t *new_node = node_create(item);
    if (new_node == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    if (list->size == 0) {
        list->head = new_node;
        list->tail = new_node;
    } else {
        list->tail->next = new_node;
        list->tail = new_node;
    }
    list->size++;

    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_slist_pop_front(ironstruct_slist_t *list, void **out_item)
{
    if (list == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (list->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }

    slist_node_t *old_head = list->head;
    *out_item = old_head->element;
    list->head = old_head->next;
    free(old_head);

    list->size--;
    if (list->size == 0) {
        list->tail = NULL;
    }

    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_slist_pop_back(ironstruct_slist_t *list, void **out_item)
{
    if (list == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (list->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }

    if (list->size == 1) {
        *out_item = list->tail->element;
        free(list->tail);
        list->head = NULL;
        list->tail = NULL;
        list->size = 0;
        return IRONSTRUCT_SUCCESS;
    }

    slist_node_t *curr = list->head;
    while (curr->next != list->tail) {
        curr = curr->next;
    }

    *out_item = list->tail->element;
    free(list->tail);
    curr->next = NULL;
    list->tail = curr;
    list->size--;

    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_slist_peek_front(const ironstruct_slist_t *list, void **out_item)
{
    if (list == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (list->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }

    *out_item = list->head->element;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_slist_peek_back(const ironstruct_slist_t *list, void **out_item)
{
    if (list == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (list->size == 0) {
        return IRONSTRUCT_NOT_FOUND;
    }

    *out_item = list->tail->element;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_slist_insert_at(ironstruct_slist_t *list, size_t index, void *item)
{
    if (list == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (index > list->size) {
        return IRONSTRUCT_NOT_FOUND;
    }

    if (index == 0) {
        return ironstruct_slist_push_front(list, item);
    }
    if (index == list->size) {
        return ironstruct_slist_push_back(list, item);
    }

    slist_node_t *new_node = node_create(item);
    if (new_node == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }

    slist_node_t *curr = list->head;
    for (size_t i = 0; i < index - 1; i++) {
        curr = curr->next;
    }

    new_node->next = curr->next;
    curr->next = new_node;
    list->size++;

    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t
ironstruct_slist_remove_at(ironstruct_slist_t *list, size_t index, void **out_item)
{
    if (list == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (index >= list->size) {
        return IRONSTRUCT_NOT_FOUND;
    }

    if (index == 0) {
        void *tmp = NULL;
        ironstruct_status_t status = ironstruct_slist_pop_front(list, &tmp);
        if (status == IRONSTRUCT_SUCCESS) {
            if (out_item != NULL) {
                *out_item = tmp;
            } else if (list->destroy_fn != NULL) {
                list->destroy_fn(tmp);
            }
        }
        return status;
    }

    if (index == list->size - 1) {
        void *tmp = NULL;
        ironstruct_status_t status = ironstruct_slist_pop_back(list, &tmp);
        if (status == IRONSTRUCT_SUCCESS) {
            if (out_item != NULL) {
                *out_item = tmp;
            } else if (list->destroy_fn != NULL) {
                list->destroy_fn(tmp);
            }
        }
        return status;
    }

    slist_node_t *curr = list->head;
    for (size_t i = 0; i < index - 1; i++) {
        curr = curr->next;
    }

    slist_node_t *to_remove = curr->next;
    curr->next = to_remove->next;
    list->size--;

    if (out_item != NULL) {
        *out_item = to_remove->element;
    } else if (list->destroy_fn != NULL) {
        list->destroy_fn(to_remove->element);
    }
    free(to_remove);

    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t
ironstruct_slist_get_at(const ironstruct_slist_t *list, size_t index, void **out_item)
{
    if (list == NULL || out_item == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (index >= list->size) {
        return IRONSTRUCT_NOT_FOUND;
    }

    slist_node_t *curr = list->head;
    for (size_t i = 0; i < index; i++) {
        curr = curr->next;
    }

    *out_item = curr->element;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t
ironstruct_slist_take(const ironstruct_slist_t *list, size_t n, ironstruct_slist_t **out_taken)
{
    if (list == NULL || out_taken == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (list->copy_fn == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_slist_t *new_list = NULL;
    ironstruct_status_t status =
        ironstruct_slist_create(&new_list, list->destroy_fn, list->copy_fn, list->show_fn);
    if (status != IRONSTRUCT_SUCCESS) {
        return status;
    }

    size_t count = (n > list->size) ? list->size : n;
    slist_node_t *curr = list->head;
    for (size_t i = 0; i < count; i++) {
        void *copied = NULL;
        status = list->copy_fn(curr->element, &copied);
        if (status != IRONSTRUCT_SUCCESS) {
            ironstruct_slist_destroy(new_list);
            return status;
        }
        status = ironstruct_slist_push_back(new_list, copied);
        if (status != IRONSTRUCT_SUCCESS) {
            if (list->destroy_fn != NULL) {
                list->destroy_fn(copied);
            }
            ironstruct_slist_destroy(new_list);
            return status;
        }
        curr = curr->next;
    }

    *out_taken = new_list;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t
ironstruct_slist_drop(const ironstruct_slist_t *list, size_t n, ironstruct_slist_t **out_dropped)
{
    if (list == NULL || out_dropped == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (list->copy_fn == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_slist_t *new_list = NULL;
    ironstruct_status_t status =
        ironstruct_slist_create(&new_list, list->destroy_fn, list->copy_fn, list->show_fn);
    if (status != IRONSTRUCT_SUCCESS) {
        return status;
    }

    size_t start_index = (n > list->size) ? list->size : n;
    slist_node_t *curr = list->head;
    for (size_t i = 0; i < start_index; i++) {
        curr = curr->next;
    }

    while (curr != NULL) {
        void *copied = NULL;
        status = list->copy_fn(curr->element, &copied);
        if (status != IRONSTRUCT_SUCCESS) {
            ironstruct_slist_destroy(new_list);
            return status;
        }
        status = ironstruct_slist_push_back(new_list, copied);
        if (status != IRONSTRUCT_SUCCESS) {
            if (list->destroy_fn != NULL) {
                list->destroy_fn(copied);
            }
            ironstruct_slist_destroy(new_list);
            return status;
        }
        curr = curr->next;
    }

    *out_dropped = new_list;
    return IRONSTRUCT_SUCCESS;
}

ironstruct_status_t ironstruct_slist_partition(const ironstruct_slist_t *list,
                                               ironstruct_element_predicate_fn predicate,
                                               ironstruct_slist_t **out_true,
                                               ironstruct_slist_t **out_false)
{
    if (list == NULL || predicate == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (out_true == NULL && out_false == NULL) {
        return IRONSTRUCT_ERROR;
    }
    if (list->copy_fn == NULL) {
        return IRONSTRUCT_ERROR;
    }

    ironstruct_slist_t *true_list = NULL;
    ironstruct_slist_t *false_list = NULL;
    ironstruct_status_t status;

    if (out_true != NULL) {
        status =
            ironstruct_slist_create(&true_list, list->destroy_fn, list->copy_fn, list->show_fn);
        if (status != IRONSTRUCT_SUCCESS) {
            return status;
        }
    }
    if (out_false != NULL) {
        status =
            ironstruct_slist_create(&false_list, list->destroy_fn, list->copy_fn, list->show_fn);
        if (status != IRONSTRUCT_SUCCESS) {
            if (true_list)
                ironstruct_slist_destroy(true_list);
            return status;
        }
    }

    slist_node_t *curr = list->head;
    while (curr != NULL) {
        bool condition = predicate(curr->element);
        ironstruct_slist_t *target_list = condition ? true_list : false_list;

        if (target_list != NULL) {
            void *copied = NULL;
            status = list->copy_fn(curr->element, &copied);
            if (status != IRONSTRUCT_SUCCESS) {
                if (true_list)
                    ironstruct_slist_destroy(true_list);
                if (false_list)
                    ironstruct_slist_destroy(false_list);
                return status;
            }
            status = ironstruct_slist_push_back(target_list, copied);
            if (status != IRONSTRUCT_SUCCESS) {
                if (list->destroy_fn != NULL) {
                    list->destroy_fn(copied);
                }
                if (true_list)
                    ironstruct_slist_destroy(true_list);
                if (false_list)
                    ironstruct_slist_destroy(false_list);
                return status;
            }
        }
        curr = curr->next;
    }

    if (out_true != NULL) {
        *out_true = true_list;
    }
    if (out_false != NULL) {
        *out_false = false_list;
    }

    return IRONSTRUCT_SUCCESS;
}

void ironstruct_slist_show(const ironstruct_slist_t *list)
{
    if (list == NULL || list->show_fn == NULL) {
        return;
    }
    slist_node_t *curr = list->head;
    while (curr != NULL) {
        list->show_fn(curr->element);
        curr = curr->next;
    }
}

size_t ironstruct_slist_size(const ironstruct_slist_t *list)
{
    if (list == NULL) {
        return 0;
    }
    return list->size;
}

bool ironstruct_slist_is_empty(const ironstruct_slist_t *list)
{
    if (list == NULL) {
        return true;
    }
    return list->size == 0;
}
