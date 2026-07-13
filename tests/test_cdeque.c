#include "acutest.h"
#include "ironstruct/cdeque.h"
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

void test_cdeque_create_and_lifecycle(void)
{
    ironstruct_cdeque_t *deque = NULL;
    ironstruct_status_t status;

    status = ironstruct_cdeque_create(&deque, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(deque != NULL);
    TEST_CHECK(ironstruct_cdeque_is_empty(deque) == true);
    TEST_CHECK(ironstruct_cdeque_size(deque) == 0);

    ironstruct_cdeque_destroy(deque);

    // NULL guard
    status = ironstruct_cdeque_create(NULL, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_ERROR);
}

void test_cdeque_push_pop_front_and_back(void)
{
    ironstruct_cdeque_t *deque = NULL;
    ironstruct_cdeque_create(&deque, NULL, NULL, NULL);

    // push_back: [10, 20, 30]
    ironstruct_cdeque_push_back(deque, (void *)10);
    ironstruct_cdeque_push_back(deque, (void *)20);
    ironstruct_cdeque_push_back(deque, (void *)30);
    TEST_CHECK(ironstruct_cdeque_size(deque) == 3);

    void *item = NULL;

    // peek_front and peek_back
    ironstruct_cdeque_peek_front(deque, &item);
    TEST_CHECK(item == (void *)10);
    ironstruct_cdeque_peek_back(deque, &item);
    TEST_CHECK(item == (void *)30);
    TEST_CHECK(ironstruct_cdeque_size(deque) == 3);

    // pop_front: [20, 30]
    ironstruct_cdeque_pop_front(deque, &item);
    TEST_CHECK(item == (void *)10);
    TEST_CHECK(ironstruct_cdeque_size(deque) == 2);

    // pop_back: [20]
    ironstruct_cdeque_pop_back(deque, &item);
    TEST_CHECK(item == (void *)30);
    TEST_CHECK(ironstruct_cdeque_size(deque) == 1);

    // pop_front the last element
    ironstruct_cdeque_pop_front(deque, &item);
    TEST_CHECK(item == (void *)20);
    TEST_CHECK(ironstruct_cdeque_is_empty(deque) == true);

    ironstruct_cdeque_destroy(deque);
}

void test_cdeque_push_front_ordering(void)
{
    ironstruct_cdeque_t *deque = NULL;
    ironstruct_cdeque_create(&deque, NULL, NULL, NULL);

    // push_front repeatedly: front is always the newest
    ironstruct_cdeque_push_front(deque, (void *)30);
    ironstruct_cdeque_push_front(deque, (void *)20);
    ironstruct_cdeque_push_front(deque, (void *)10);
    // logical order front→back: [10, 20, 30]

    void *item = NULL;
    ironstruct_cdeque_pop_front(deque, &item);
    TEST_CHECK(item == (void *)10);
    ironstruct_cdeque_pop_front(deque, &item);
    TEST_CHECK(item == (void *)20);
    ironstruct_cdeque_pop_front(deque, &item);
    TEST_CHECK(item == (void *)30);
    TEST_CHECK(ironstruct_cdeque_is_empty(deque) == true);

    ironstruct_cdeque_destroy(deque);
}

void test_cdeque_interleaved_push_pop(void)
{
    ironstruct_cdeque_t *deque = NULL;
    ironstruct_cdeque_create(&deque, NULL, NULL, NULL);

    // Build [1, 2, 3, 4, 5] via alternating front and back pushes
    ironstruct_cdeque_push_back(deque, (void *)3);   // [3]
    ironstruct_cdeque_push_front(deque, (void *)2);  // [2, 3]
    ironstruct_cdeque_push_back(deque, (void *)4);   // [2, 3, 4]
    ironstruct_cdeque_push_front(deque, (void *)1);  // [1, 2, 3, 4]
    ironstruct_cdeque_push_back(deque, (void *)5);   // [1, 2, 3, 4, 5]

    TEST_CHECK(ironstruct_cdeque_size(deque) == 5);

    void *item = NULL;
    ironstruct_cdeque_peek_front(deque, &item);
    TEST_CHECK(item == (void *)1);
    ironstruct_cdeque_peek_back(deque, &item);
    TEST_CHECK(item == (void *)5);

    // Drain from front and verify order
    for (int expected = 1; expected <= 5; expected++) {
        ironstruct_cdeque_pop_front(deque, &item);
        TEST_CHECK(item == (void *)(intptr_t)expected);
    }
    TEST_CHECK(ironstruct_cdeque_is_empty(deque) == true);

    ironstruct_cdeque_destroy(deque);
}

void test_cdeque_empty_bounds(void)
{
    ironstruct_cdeque_t *deque = NULL;
    void *item = NULL;

    ironstruct_cdeque_create(&deque, NULL, NULL, NULL);

    TEST_CHECK(ironstruct_cdeque_pop_front(deque, &item) == IRONSTRUCT_NOT_FOUND);
    TEST_CHECK(ironstruct_cdeque_pop_back(deque, &item) == IRONSTRUCT_NOT_FOUND);
    TEST_CHECK(ironstruct_cdeque_peek_front(deque, &item) == IRONSTRUCT_NOT_FOUND);
    TEST_CHECK(ironstruct_cdeque_peek_back(deque, &item) == IRONSTRUCT_NOT_FOUND);

    ironstruct_cdeque_destroy(deque);
}

void test_cdeque_single_element(void)
{
    ironstruct_cdeque_t *deque = NULL;
    ironstruct_cdeque_create(&deque, NULL, NULL, NULL);

    ironstruct_cdeque_push_back(deque, (void *)42);

    void *item = NULL;
    ironstruct_cdeque_peek_front(deque, &item);
    TEST_CHECK(item == (void *)42);
    ironstruct_cdeque_peek_back(deque, &item);
    TEST_CHECK(item == (void *)42);

    // pop from back — must leave deque empty and sentinel consistent
    ironstruct_cdeque_pop_back(deque, &item);
    TEST_CHECK(item == (void *)42);
    TEST_CHECK(ironstruct_cdeque_is_empty(deque) == true);

    // re-use after empty — sentinel must still be valid
    ironstruct_cdeque_push_front(deque, (void *)99);
    TEST_CHECK(ironstruct_cdeque_size(deque) == 1);
    ironstruct_cdeque_pop_front(deque, &item);
    TEST_CHECK(item == (void *)99);

    ironstruct_cdeque_destroy(deque);
}

void test_cdeque_callbacks(void)
{
    ironstruct_cdeque_t *deque = NULL;
    ironstruct_cdeque_t *clone = NULL;
    ironstruct_status_t status;

    g_destroy_calls = 0;
    g_show_calls = 0;

    ironstruct_cdeque_create(&deque, test_destroy_callback, test_copy_callback, test_show_callback);

    ironstruct_cdeque_push_back(deque, duplicate_string("alpha"));
    ironstruct_cdeque_push_back(deque, duplicate_string("beta"));
    ironstruct_cdeque_push_back(deque, duplicate_string("gamma"));

    // show — front to back
    ironstruct_cdeque_show(deque);
    TEST_CHECK(g_show_calls == 3);

    // clone
    status = ironstruct_cdeque_clone(deque, &clone);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(clone != NULL);
    TEST_CHECK(ironstruct_cdeque_size(clone) == 3);

    // Verify clone is a deep copy — same content, different pointers
    void *src_item = NULL, *clone_item = NULL;
    ironstruct_cdeque_peek_front(deque, &src_item);
    ironstruct_cdeque_peek_front(clone, &clone_item);
    TEST_CHECK(strcmp((char *)src_item, (char *)clone_item) == 0);
    TEST_CHECK(src_item != clone_item);

    // Verify clone preserves front-to-back order
    void *item = NULL;
    ironstruct_cdeque_pop_front(clone, &item);
    TEST_CHECK(strcmp((char *)item, "alpha") == 0);
    free(item);
    ironstruct_cdeque_pop_front(clone, &item);
    TEST_CHECK(strcmp((char *)item, "beta") == 0);
    free(item);
    ironstruct_cdeque_pop_front(clone, &item);
    TEST_CHECK(strcmp((char *)item, "gamma") == 0);
    free(item);

    ironstruct_cdeque_destroy(clone);
    TEST_CHECK(g_destroy_calls == 0);  // clone was emptied manually

    // clear source — destroy_fn invoked on all 3 remaining elements
    ironstruct_cdeque_clear(deque);
    TEST_CHECK(g_destroy_calls == 3);
    TEST_CHECK(ironstruct_cdeque_size(deque) == 0);

    ironstruct_cdeque_destroy(deque);

    // clone without copy_fn should return error
    ironstruct_cdeque_create(&deque, NULL, NULL, NULL);
    status = ironstruct_cdeque_clone(deque, &clone);
    TEST_CHECK(status == IRONSTRUCT_ERROR);
    ironstruct_cdeque_destroy(deque);
}

TEST_LIST = {{"cdeque_create_and_lifecycle", test_cdeque_create_and_lifecycle},
             {"cdeque_push_pop_front_and_back", test_cdeque_push_pop_front_and_back},
             {"cdeque_push_front_ordering", test_cdeque_push_front_ordering},
             {"cdeque_interleaved_push_pop", test_cdeque_interleaved_push_pop},
             {"cdeque_empty_boundary_conditions", test_cdeque_empty_bounds},
             {"cdeque_single_element_edge_case", test_cdeque_single_element},
             {"cdeque_element_callbacks_and_clone", test_cdeque_callbacks},
             {NULL, NULL}};
