#include "acutest.h"
#include "ironstruct/vector.h"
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

void test_vector_create_and_lifecycle(void)
{
    ironstruct_vector_t *vector = NULL;
    ironstruct_status_t status;

    status = ironstruct_vector_create(&vector, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(vector != NULL);
    TEST_CHECK(ironstruct_vector_is_empty(vector) == true);
    TEST_CHECK(ironstruct_vector_size(vector) == 0);
    TEST_CHECK(ironstruct_vector_capacity(vector) >= 1);

    ironstruct_vector_destroy(vector);

    // NULL guard
    status = ironstruct_vector_create(NULL, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_ERROR);
}

void test_vector_push_pop_back(void)
{
    ironstruct_vector_t *vector = NULL;
    ironstruct_status_t status;

    status = ironstruct_vector_create(&vector, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);

    status = ironstruct_vector_push_back(vector, (void *)10);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(ironstruct_vector_size(vector) == 1);

    ironstruct_vector_push_back(vector, (void *)20);
    ironstruct_vector_push_back(vector, (void *)30);
    TEST_CHECK(ironstruct_vector_size(vector) == 3);

    void *item = NULL;
    status = ironstruct_vector_pop_back(vector, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)30);
    TEST_CHECK(ironstruct_vector_size(vector) == 2);

    ironstruct_vector_pop_back(vector, &item);
    TEST_CHECK(item == (void *)20);
    ironstruct_vector_pop_back(vector, &item);
    TEST_CHECK(item == (void *)10);

    // pop from empty
    status = ironstruct_vector_pop_back(vector, &item);
    TEST_CHECK(status == IRONSTRUCT_NOT_FOUND);

    ironstruct_vector_destroy(vector);
}

void test_vector_get_set(void)
{
    ironstruct_vector_t *vector = NULL;

    g_destroy_calls = 0;

    ironstruct_vector_create(&vector, test_destroy_callback, NULL, NULL);
    ironstruct_vector_push_back(vector, duplicate_string("alpha"));
    ironstruct_vector_push_back(vector, duplicate_string("beta"));
    ironstruct_vector_push_back(vector, duplicate_string("gamma"));

    // get
    void *item = NULL;
    ironstruct_status_t status = ironstruct_vector_get(vector, 1, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(strcmp((char *)item, "beta") == 0);

    // out-of-bounds get
    status = ironstruct_vector_get(vector, 99, &item);
    TEST_CHECK(status == IRONSTRUCT_NOT_FOUND);

    // set — destroy_fn must be called on the old element
    status = ironstruct_vector_set(vector, 1, duplicate_string("delta"));
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(g_destroy_calls == 1);

    status = ironstruct_vector_get(vector, 1, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(strcmp((char *)item, "delta") == 0);

    // out-of-bounds set
    status = ironstruct_vector_set(vector, 99, NULL);
    TEST_CHECK(status == IRONSTRUCT_NOT_FOUND);

    ironstruct_vector_destroy(vector);
    // alpha, delta, gamma destroyed (3 more)
    TEST_CHECK(g_destroy_calls == 4);
}

void test_vector_insert_remove(void)
{
    ironstruct_vector_t *vector = NULL;
    ironstruct_status_t status;

    ironstruct_vector_create(&vector, NULL, NULL, NULL);
    ironstruct_vector_push_back(vector, (void *)10);
    ironstruct_vector_push_back(vector, (void *)30);
    // [10, 30]

    // insert at middle
    status = ironstruct_vector_insert(vector, 1, (void *)20);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(ironstruct_vector_size(vector) == 3);
    // [10, 20, 30]

    // insert at front
    status = ironstruct_vector_insert(vector, 0, (void *)5);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    // [5, 10, 20, 30]

    // insert at end (equivalent to push_back)
    status = ironstruct_vector_insert(vector, 4, (void *)40);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    // [5, 10, 20, 30, 40]

    // verify order
    void *item = NULL;
    ironstruct_vector_get(vector, 0, &item);
    TEST_CHECK(item == (void *)5);
    ironstruct_vector_get(vector, 1, &item);
    TEST_CHECK(item == (void *)10);
    ironstruct_vector_get(vector, 2, &item);
    TEST_CHECK(item == (void *)20);
    ironstruct_vector_get(vector, 3, &item);
    TEST_CHECK(item == (void *)30);
    ironstruct_vector_get(vector, 4, &item);
    TEST_CHECK(item == (void *)40);

    // insert out of bounds
    status = ironstruct_vector_insert(vector, 99, (void *)0);
    TEST_CHECK(status == IRONSTRUCT_NOT_FOUND);

    // remove from middle — caller receives ownership
    status = ironstruct_vector_remove(vector, 2, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)20);
    TEST_CHECK(ironstruct_vector_size(vector) == 4);
    // [5, 10, 30, 40]

    ironstruct_vector_get(vector, 2, &item);
    TEST_CHECK(item == (void *)30);

    // remove from front
    status = ironstruct_vector_remove(vector, 0, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)5);
    // [10, 30, 40]

    // remove out of bounds
    status = ironstruct_vector_remove(vector, 99, &item);
    TEST_CHECK(status == IRONSTRUCT_NOT_FOUND);

    ironstruct_vector_destroy(vector);
}

void test_vector_remove_with_destroy(void)
{
    ironstruct_vector_t *vector = NULL;

    g_destroy_calls = 0;

    ironstruct_vector_create(&vector, test_destroy_callback, NULL, NULL);
    ironstruct_vector_push_back(vector, duplicate_string("alpha"));
    ironstruct_vector_push_back(vector, duplicate_string("beta"));
    ironstruct_vector_push_back(vector, duplicate_string("gamma"));

    // Remove with NULL out_item — destroy_fn must be invoked
    ironstruct_vector_remove(vector, 1, NULL);
    TEST_CHECK(g_destroy_calls == 1);
    TEST_CHECK(ironstruct_vector_size(vector) == 2);

    ironstruct_vector_destroy(vector);
    // alpha + gamma destroyed during destroy
    TEST_CHECK(g_destroy_calls == 3);
}

void test_vector_reserve(void)
{
    ironstruct_vector_t *vector = NULL;

    ironstruct_vector_create(&vector, NULL, NULL, NULL);

    // Reserve below current capacity — should be a no-op
    size_t cap_before = ironstruct_vector_capacity(vector);
    ironstruct_vector_reserve(vector, 2);
    TEST_CHECK(ironstruct_vector_capacity(vector) == cap_before);

    // Reserve a large amount
    ironstruct_status_t status = ironstruct_vector_reserve(vector, 100);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(ironstruct_vector_capacity(vector) >= 100);
    TEST_CHECK(ironstruct_vector_size(vector) == 0);  // size must remain unchanged

    ironstruct_vector_destroy(vector);
}

void test_vector_growth(void)
{
    ironstruct_vector_t *vector = NULL;
    ironstruct_vector_create(&vector, NULL, NULL, NULL);

    // Push 100 elements — triggers multiple capacity doublings
    for (int i = 0; i < 100; i++) {
        ironstruct_status_t status = ironstruct_vector_push_back(vector, (void *)(intptr_t)i);
        TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    }
    TEST_CHECK(ironstruct_vector_size(vector) == 100);

    // Verify all elements are in order
    for (int i = 0; i < 100; i++) {
        void *item = NULL;
        ironstruct_vector_get(vector, (size_t)i, &item);
        TEST_CHECK(item == (void *)(intptr_t)i);
    }

    ironstruct_vector_destroy(vector);
}

void test_vector_clone(void)
{
    ironstruct_vector_t *vector = NULL;
    ironstruct_vector_t *clone = NULL;
    ironstruct_status_t status;

    g_destroy_calls = 0;
    g_show_calls = 0;

    ironstruct_vector_create(&vector, test_destroy_callback, test_copy_callback,
                             test_show_callback);
    ironstruct_vector_push_back(vector, duplicate_string("alpha"));
    ironstruct_vector_push_back(vector, duplicate_string("beta"));
    ironstruct_vector_push_back(vector, duplicate_string("gamma"));

    // show
    ironstruct_vector_show(vector);
    TEST_CHECK(g_show_calls == 3);

    // clone
    status = ironstruct_vector_clone(vector, &clone);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(clone != NULL);
    TEST_CHECK(ironstruct_vector_size(clone) == 3);

    // Verify elements are deep copies (same content, different pointers)
    void *src_item = NULL, *clone_item = NULL;
    ironstruct_vector_get(vector, 0, &src_item);
    ironstruct_vector_get(clone, 0, &clone_item);
    TEST_CHECK(strcmp((char *)src_item, (char *)clone_item) == 0);
    TEST_CHECK(src_item != clone_item);

    // Destroy clone
    ironstruct_vector_destroy(clone);
    TEST_CHECK(g_destroy_calls == 3);

    // clear then destroy original
    g_destroy_calls = 0;
    ironstruct_vector_clear(vector);
    TEST_CHECK(g_destroy_calls == 3);
    TEST_CHECK(ironstruct_vector_is_empty(vector) == true);

    ironstruct_vector_destroy(vector);

    // clone without copy_fn should return error
    ironstruct_vector_create(&vector, NULL, NULL, NULL);
    status = ironstruct_vector_clone(vector, &clone);
    TEST_CHECK(status == IRONSTRUCT_ERROR);
    ironstruct_vector_destroy(vector);
}

TEST_LIST = {{"vector_create_and_lifecycle", test_vector_create_and_lifecycle},
             {"vector_push_pop_back", test_vector_push_pop_back},
             {"vector_get_and_set", test_vector_get_set},
             {"vector_insert_and_remove", test_vector_insert_remove},
             {"vector_remove_with_destroy_fn", test_vector_remove_with_destroy},
             {"vector_reserve", test_vector_reserve},
             {"vector_growth_resizing", test_vector_growth},
             {"vector_clone_and_show", test_vector_clone},
             {NULL, NULL}};
