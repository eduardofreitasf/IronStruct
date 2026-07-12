#include "acutest.h"
#include "ironstruct/block_stack.h"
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

void test_block_stack_basic_ops(void)
{
    ironstruct_block_stack_t *stack = NULL;
    ironstruct_status_t status;

    // Create block stack with capacity 3 per block
    status = ironstruct_block_stack_create(&stack, 3, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(stack != NULL);
    TEST_CHECK(ironstruct_block_stack_is_empty(stack) == true);
    TEST_CHECK(ironstruct_block_stack_size(stack) == 0);

    // Push 3 integer elements (as pointers) - fills first block
    status = ironstruct_block_stack_push(stack, (void *)10);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(ironstruct_block_stack_is_empty(stack) == false);
    TEST_CHECK(ironstruct_block_stack_size(stack) == 1);

    status = ironstruct_block_stack_push(stack, (void *)20);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    status = ironstruct_block_stack_push(stack, (void *)30);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(ironstruct_block_stack_size(stack) == 3);

    // Peek
    void *item = NULL;
    status = ironstruct_block_stack_peek(stack, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)30);
    TEST_CHECK(ironstruct_block_stack_size(stack) == 3);

    // Pop LIFO order
    status = ironstruct_block_stack_pop(stack, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)30);
    TEST_CHECK(ironstruct_block_stack_size(stack) == 2);

    status = ironstruct_block_stack_pop(stack, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)20);
    TEST_CHECK(ironstruct_block_stack_size(stack) == 1);

    status = ironstruct_block_stack_pop(stack, &item);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(item == (void *)10);
    TEST_CHECK(ironstruct_block_stack_size(stack) == 0);
    TEST_CHECK(ironstruct_block_stack_is_empty(stack) == true);

    ironstruct_block_stack_destroy(stack);
}

void test_block_stack_empty_bounds(void)
{
    ironstruct_block_stack_t *stack = NULL;
    ironstruct_status_t status;
    void *item = NULL;

    // Verify invalid capacity returns error
    status = ironstruct_block_stack_create(&stack, 0, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_ERROR);

    // Create valid stack
    status = ironstruct_block_stack_create(&stack, 5, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);

    status = ironstruct_block_stack_pop(stack, &item);
    TEST_CHECK(status == IRONSTRUCT_NOT_FOUND);

    status = ironstruct_block_stack_peek(stack, &item);
    TEST_CHECK(status == IRONSTRUCT_NOT_FOUND);

    ironstruct_block_stack_destroy(stack);
}

void test_block_stack_growth(void)
{
    ironstruct_block_stack_t *stack = NULL;
    ironstruct_status_t status;

    // Create stack with 4 capacity per block
    status = ironstruct_block_stack_create(&stack, 4, NULL, NULL, NULL);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);

    // Push 15 elements (triggers 4 blocks: 4 + 4 + 4 + 3 elements)
    for (int i = 0; i < 15; i++) {
        status = ironstruct_block_stack_push(stack, (void *)(intptr_t)i);
        TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    }
    TEST_CHECK(ironstruct_block_stack_size(stack) == 15);

    // Pop all and verify LIFO order
    void *item = NULL;
    for (int i = 14; i >= 0; i--) {
        status = ironstruct_block_stack_pop(stack, &item);
        TEST_CHECK(status == IRONSTRUCT_SUCCESS);
        TEST_CHECK(item == (void *)(intptr_t)i);
    }
    TEST_CHECK(ironstruct_block_stack_is_empty(stack) == true);

    ironstruct_block_stack_destroy(stack);
}

void test_block_stack_callbacks(void)
{
    ironstruct_block_stack_t *stack = NULL;
    ironstruct_status_t status;

    g_destroy_calls = 0;
    g_show_calls = 0;

    status = ironstruct_block_stack_create(&stack, 2, test_destroy_callback, test_copy_callback,
                                           test_show_callback);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);

    // Push dynamic memory elements (triggers 2 blocks: 2 + 1 elements)
    status = ironstruct_block_stack_push(stack, duplicate_string("alpha"));
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    status = ironstruct_block_stack_push(stack, duplicate_string("beta"));
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    status = ironstruct_block_stack_push(stack, duplicate_string("gamma"));
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);

    // Verify Show
    ironstruct_block_stack_show(stack);
    TEST_CHECK(g_show_calls == 3);

    // Clone Stack
    ironstruct_block_stack_t *clone = NULL;
    status = ironstruct_block_stack_clone(stack, &clone);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(clone != NULL);
    TEST_CHECK(ironstruct_block_stack_size(clone) == 3);

    // Verify clone values (must be in the same order and distinct pointers)
    void *item1 = NULL, *item2 = NULL;
    status = ironstruct_block_stack_peek(stack, &item1);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    status = ironstruct_block_stack_peek(clone, &item2);
    TEST_CHECK(status == IRONSTRUCT_SUCCESS);
    TEST_CHECK(strcmp((char *)item1, (char *)item2) == 0);
    TEST_CHECK(item1 != item2);  // deep copy check

    // Destroy clone
    ironstruct_block_stack_destroy(clone);
    // 3 elements should be destroyed
    TEST_CHECK(g_destroy_calls == 3);

    // Clear source stack
    g_destroy_calls = 0;
    ironstruct_block_stack_clear(stack);
    TEST_CHECK(g_destroy_calls == 3);
    TEST_CHECK(ironstruct_block_stack_size(stack) == 0);

    ironstruct_block_stack_destroy(stack);
}

TEST_LIST = {{"block_stack_basic_operations", test_block_stack_basic_ops},
             {"block_stack_empty_boundary_conditions", test_block_stack_empty_bounds},
             {"block_stack_growth_resizing", test_block_stack_growth},
             {"block_stack_element_callbacks_and_clone", test_block_stack_callbacks},
             {NULL, NULL}};
