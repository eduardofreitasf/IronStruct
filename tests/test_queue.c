#include "acutest.h"
#include "ironstruct/queue.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int g_destroy_calls = 0;
static int g_show_calls = 0;

static void test_destroy_callback(void *element)
{
    g_destroy_calls++;
    free(element);
}

static ironstruct_status_t test_copy_callback(const void *element, void **out_copy)
{
    if (element == NULL || out_copy == NULL) {
        return IRONSTRUCT_ERROR;
    }
    const char *src = (const char *)element;
    char *dst = malloc(strlen(src) + 1);
    if (dst == NULL) {
        return IRONSTRUCT_ALLOC_FAILURE;
    }
    strcpy(dst, src);
    *out_copy = dst;
    return IRONSTRUCT_SUCCESS;
}

static void test_show_callback(const void *element)
{
    (void)element;
    g_show_calls++;
}

static char *duplicate_string(const char *src)
{
    if (src == NULL) {
        return NULL;
    }
    char *dst = malloc(strlen(src) + 1);
    if (dst != NULL) {
        strcpy(dst, src);
    }
    return dst;
}

void test_queue_create_and_lifecycle(void)
{
    ironstruct_queue_t *queue = NULL;
    ironstruct_status_t status;

    status = ironstruct_queue_create(&queue, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(queue != NULL);
    TEST_CHECK(ironstruct_queue_is_empty(queue) == true);
    TEST_CHECK(ironstruct_queue_size(queue) == 0);

    ironstruct_queue_destroy(queue);

    // NULL guard
    status = ironstruct_queue_create(NULL, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_ERROR);
}

void test_queue_fifo_order(void)
{
    ironstruct_queue_t *queue = NULL;
    ironstruct_status_t status;

    ironstruct_queue_create(&queue, NULL, NULL, NULL);

    ironstruct_queue_enqueue(queue, (void *)10);
    ironstruct_queue_enqueue(queue, (void *)20);
    ironstruct_queue_enqueue(queue, (void *)30);
    TEST_CHECK(ironstruct_queue_size(queue) == 3);
    TEST_CHECK(ironstruct_queue_is_empty(queue) == false);

    void *item = NULL;

    // peek front and back without removal
    status = ironstruct_queue_peek_front(queue, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)10);
    TEST_CHECK(ironstruct_queue_size(queue) == 3);

    status = ironstruct_queue_peek_back(queue, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)30);
    TEST_CHECK(ironstruct_queue_size(queue) == 3);

    // dequeue in FIFO order
    status = ironstruct_queue_dequeue(queue, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)10);

    status = ironstruct_queue_dequeue(queue, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)20);

    status = ironstruct_queue_dequeue(queue, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)30);

    TEST_CHECK(ironstruct_queue_is_empty(queue) == true);

    ironstruct_queue_destroy(queue);
}

void test_queue_empty_bounds(void)
{
    ironstruct_queue_t *queue = NULL;
    void *item = NULL;

    ironstruct_queue_create(&queue, NULL, NULL, NULL);

    TEST_CHECK(ironstruct_queue_dequeue(queue, &item) == IRONSTRUCT_NOT_FOUND);
    TEST_CHECK(ironstruct_queue_peek_front(queue, &item) == IRONSTRUCT_NOT_FOUND);
    TEST_CHECK(ironstruct_queue_peek_back(queue, &item) == IRONSTRUCT_NOT_FOUND);

    ironstruct_queue_destroy(queue);
}

void test_queue_growth_and_wraparound(void)
{
    ironstruct_queue_t *queue = NULL;
    ironstruct_queue_create(&queue, NULL, NULL, NULL);

    // Enqueue 5 elements, dequeue 3 — forces head to advance into the buffer
    for (int i = 0; i < 5; i++) {
        ironstruct_queue_enqueue(queue, (void *)(intptr_t)i);
    }
    void *item = NULL;
    for (int i = 0; i < 3; i++) {
        ironstruct_queue_dequeue(queue, &item);
    }
    // Queue now holds [3, 4] with head somewhere in the middle of the buffer

    // Enqueue enough elements to exceed initial capacity — triggers wrap-around grow
    for (int i = 5; i < 20; i++) {
        ironstruct_status_t status = ironstruct_queue_enqueue(queue, (void *)(intptr_t)i);
        TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    }
    // Queue should now hold 3, 4, 5, ..., 19 — 17 elements
    TEST_CHECK(ironstruct_queue_size(queue) == 17);

    // Dequeue all and verify FIFO order starting from 3
    for (int i = 3; i < 20; i++) {
        ironstruct_status_t status = ironstruct_queue_dequeue(queue, &item);
        TEST_CHECK(status == IRONSTRUCT_SUCCESS);
        TEST_CHECK(item == (void *)(intptr_t)i);
    }
    TEST_CHECK(ironstruct_queue_is_empty(queue) == true);

    ironstruct_queue_destroy(queue);
}

void test_queue_callbacks(void)
{
    ironstruct_queue_t *queue = NULL;
    ironstruct_queue_t *clone = NULL;
    ironstruct_status_t status;

    g_destroy_calls = 0;
    g_show_calls = 0;

    ironstruct_queue_create(&queue, test_destroy_callback, test_copy_callback, test_show_callback);

    ironstruct_queue_enqueue(queue, duplicate_string("alpha"));
    ironstruct_queue_enqueue(queue, duplicate_string("beta"));
    ironstruct_queue_enqueue(queue, duplicate_string("gamma"));

    // show — iterates front to back
    ironstruct_queue_show(queue);
    TEST_CHECK(g_show_calls == 3);

    // clone
    status = ironstruct_queue_clone(queue, &clone);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(clone != NULL);
    TEST_CHECK(ironstruct_queue_size(clone) == 3);

    // Verify clone is a deep copy — same content, different pointers
    void *src_item = NULL, *clone_item = NULL;
    ironstruct_queue_peek_front(queue, &src_item);
    ironstruct_queue_peek_front(clone, &clone_item);
    TEST_CHECK(strcmp((char *)src_item, (char *)clone_item) == 0);
    TEST_CHECK(src_item != clone_item);

    // Verify FIFO order is preserved in clone
    void *item = NULL;
    ironstruct_queue_dequeue(clone, &item);
    TEST_CHECK(strcmp((char *)item, "alpha") == 0);
    free(item);
    ironstruct_queue_dequeue(clone, &item);
    TEST_CHECK(strcmp((char *)item, "beta") == 0);
    free(item);
    ironstruct_queue_dequeue(clone, &item);
    TEST_CHECK(strcmp((char *)item, "gamma") == 0);
    free(item);

    ironstruct_queue_destroy(clone);
    TEST_CHECK(g_destroy_calls == 0);  // clone was emptied manually

    // clear source — destroy_fn invoked on all 3 remaining elements
    ironstruct_queue_clear(queue);
    TEST_CHECK(g_destroy_calls == 3);
    TEST_CHECK(ironstruct_queue_size(queue) == 0);

    ironstruct_queue_destroy(queue);

    // clone without copy_fn should return error
    ironstruct_queue_create(&queue, NULL, NULL, NULL);
    status = ironstruct_queue_clone(queue, &clone);
    TEST_CHECK(status == IRONSTRUCT_ERROR);
    ironstruct_queue_destroy(queue);
}

TEST_LIST = {{"queue_create_and_lifecycle", test_queue_create_and_lifecycle},
             {"queue_fifo_order_and_peek", test_queue_fifo_order},
             {"queue_empty_boundary_conditions", test_queue_empty_bounds},
             {"queue_growth_and_wraparound", test_queue_growth_and_wraparound},
             {"queue_element_callbacks_and_clone", test_queue_callbacks},
             {NULL, NULL}};
