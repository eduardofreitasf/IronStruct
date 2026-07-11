#include "acutest.h"
#include "ironstruct/common_defs.h"
#include "utils.h"
#include <stdlib.h>

/**
 * @brief Tests that the next power of two function returns correct values
 * for typical inputs and edge cases.
 */
void test_next_pow2_math(void)
{
    // Normal cases
    TEST_CHECK(ironstruct_internal_next_pow2(3) == 4);
    TEST_CHECK(ironstruct_internal_next_pow2(5) == 8);
    TEST_CHECK(ironstruct_internal_next_pow2(7) == 8);

    // Boundary/Exact match cases
    TEST_CHECK(ironstruct_internal_next_pow2(4) == 4);
    TEST_CHECK(ironstruct_internal_next_pow2(16) == 16);

    // Minimal/Zero boundary cases
    TEST_CHECK(ironstruct_internal_next_pow2(0) == 1);
    TEST_CHECK(ironstruct_internal_next_pow2(1) == 1);
}

/**
 * @brief Tests our safe allocation utility wrapper.
 */
void test_internal_malloc_success(void)
{
    size_t allocation_size = 64;

    void *ptr = ironstruct_internal_malloc(allocation_size);

    // Assert allocation succeeded
    TEST_CHECK(ptr != NULL);

    // Access memory to verify AddressSanitizer doesn't complain about bounds
    char *string_ptr = (char *)ptr;
    string_ptr[0] = 'I';
    string_ptr[allocation_size - 1] = '\0';

    free(ptr);
}

/**
 * @brief Verifies that requesting 0 bytes safely returns NULL rather than
 * implementation-defined behavior.
 */
void test_internal_malloc_zero_bytes(void)
{
    void *ptr = ironstruct_internal_malloc(0);

    TEST_CHECK(ptr == NULL);
}

// Map descriptive names to our test functions for the runner to parse
TEST_LIST = {
    {"utils_next_pow2_should_compute_correct_thresholds", test_next_pow2_math},
    {"utils_malloc_should_allocate_accessible_memory", test_internal_malloc_success},
    {"utils_malloc_zero_bytes_should_safely_return_null", test_internal_malloc_zero_bytes},
    {NULL, NULL}  // Mandatory sentinel to end the array
};