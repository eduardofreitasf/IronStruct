#include "acutest.h"
#include "ironstruct/slist.h"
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

static bool test_predicate_starts_with_a(const void *element)
{
    if (element == NULL)
        return false;
    const char *str = (const char *)element;
    return str[0] == 'a';
}

void test_slist_create_and_lifecycle(void)
{
    ironstruct_slist_t *list = NULL;
    ironstruct_status_t status;

    status = ironstruct_slist_create(&list, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(list != NULL);
    TEST_CHECK(ironstruct_slist_is_empty(list) == true);
    TEST_CHECK(ironstruct_slist_size(list) == 0);

    ironstruct_slist_destroy(list);

    // NULL guard
    status = ironstruct_slist_create(NULL, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_ERROR);
}

void test_slist_push_pop_front(void)
{
    ironstruct_slist_t *list = NULL;
    ironstruct_slist_create(&list, NULL, NULL, NULL);

    ironstruct_slist_push_front(list, (void *)10);
    ironstruct_slist_push_front(list, (void *)20);
    ironstruct_slist_push_front(list, (void *)30);

    TEST_CHECK(ironstruct_slist_size(list) == 3);

    void *item = NULL;
    ironstruct_slist_peek_front(list, &item);
    TEST_CHECK(item == (void *)30);

    ironstruct_slist_pop_front(list, &item);
    TEST_CHECK(item == (void *)30);
    ironstruct_slist_pop_front(list, &item);
    TEST_CHECK(item == (void *)20);
    ironstruct_slist_pop_front(list, &item);
    TEST_CHECK(item == (void *)10);

    TEST_CHECK(ironstruct_slist_is_empty(list) == true);

    ironstruct_slist_destroy(list);
}

void test_slist_push_pop_back(void)
{
    ironstruct_slist_t *list = NULL;
    ironstruct_slist_create(&list, NULL, NULL, NULL);

    ironstruct_slist_push_back(list, (void *)10);
    ironstruct_slist_push_back(list, (void *)20);
    ironstruct_slist_push_back(list, (void *)30);

    TEST_CHECK(ironstruct_slist_size(list) == 3);

    void *item = NULL;
    ironstruct_slist_peek_back(list, &item);
    TEST_CHECK(item == (void *)30);

    ironstruct_slist_pop_back(list, &item);
    TEST_CHECK(item == (void *)30);
    ironstruct_slist_pop_back(list, &item);
    TEST_CHECK(item == (void *)20);
    ironstruct_slist_pop_back(list, &item);
    TEST_CHECK(item == (void *)10);

    TEST_CHECK(ironstruct_slist_is_empty(list) == true);

    ironstruct_slist_destroy(list);
}

void test_slist_insert_remove_at(void)
{
    ironstruct_slist_t *list = NULL;
    ironstruct_slist_create(&list, NULL, NULL, NULL);

    ironstruct_slist_push_back(list, (void *)10);
    ironstruct_slist_push_back(list, (void *)30);

    // Insert at index 1 -> [10, 20, 30]
    ironstruct_slist_insert_at(list, 1, (void *)20);
    TEST_CHECK(ironstruct_slist_size(list) == 3);

    void *item = NULL;
    ironstruct_slist_get_at(list, 1, &item);
    TEST_CHECK(item == (void *)20);

    // Remove at index 1 -> [10, 30]
    ironstruct_slist_remove_at(list, 1, &item);
    TEST_CHECK(item == (void *)20);
    TEST_CHECK(ironstruct_slist_size(list) == 2);

    ironstruct_slist_destroy(list);
}

void test_slist_take_drop(void)
{
    ironstruct_slist_t *list = NULL;
    ironstruct_slist_t *taken = NULL;
    ironstruct_slist_t *dropped = NULL;

    ironstruct_slist_create(&list, test_destroy_callback, test_copy_callback, NULL);

    ironstruct_slist_push_back(list, duplicate_string("one"));
    ironstruct_slist_push_back(list, duplicate_string("two"));
    ironstruct_slist_push_back(list, duplicate_string("three"));
    ironstruct_slist_push_back(list, duplicate_string("four"));

    // Take 2 -> ["one", "two"]
    ironstruct_slist_take(list, 2, &taken);
    TEST_CHECK(taken != NULL);
    TEST_CHECK(ironstruct_slist_size(taken) == 2);
    void *item = NULL;
    ironstruct_slist_get_at(taken, 1, &item);
    TEST_CHECK(strcmp((char *)item, "two") == 0);

    // Drop 2 -> ["three", "four"]
    ironstruct_slist_drop(list, 2, &dropped);
    TEST_CHECK(dropped != NULL);
    TEST_CHECK(ironstruct_slist_size(dropped) == 2);
    ironstruct_slist_get_at(dropped, 0, &item);
    TEST_CHECK(strcmp((char *)item, "three") == 0);

    ironstruct_slist_destroy(taken);
    ironstruct_slist_destroy(dropped);
    ironstruct_slist_destroy(list);
}

void test_slist_partition(void)
{
    ironstruct_slist_t *list = NULL;
    ironstruct_slist_t *true_list = NULL;
    ironstruct_slist_t *false_list = NULL;

    ironstruct_slist_create(&list, test_destroy_callback, test_copy_callback, NULL);

    ironstruct_slist_push_back(list, duplicate_string("apple"));
    ironstruct_slist_push_back(list, duplicate_string("banana"));
    ironstruct_slist_push_back(list, duplicate_string("avocado"));
    ironstruct_slist_push_back(list, duplicate_string("cherry"));

    ironstruct_status_t status =
        ironstruct_slist_partition(list, test_predicate_starts_with_a, &true_list, &false_list);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);

    TEST_CHECK(true_list != NULL);
    TEST_CHECK(ironstruct_slist_size(true_list) == 2);  // apple, avocado
    TEST_CHECK(false_list != NULL);
    TEST_CHECK(ironstruct_slist_size(false_list) == 2);  // banana, cherry

    ironstruct_slist_destroy(true_list);
    ironstruct_slist_destroy(false_list);
    ironstruct_slist_destroy(list);
}

TEST_LIST = {{"slist_create_and_lifecycle", test_slist_create_and_lifecycle},
             {"slist_push_pop_front", test_slist_push_pop_front},
             {"slist_push_pop_back", test_slist_push_pop_back},
             {"slist_insert_remove_at", test_slist_insert_remove_at},
             {"slist_take_and_drop", test_slist_take_drop},
             {"slist_partition", test_slist_partition},
             {NULL, NULL}};
