/**
 * @file common_defs.h
 * @brief Global definitions and error codes for IronStruct.
 */

#ifndef IRONSTRUCT_COMMON_DEFS_H
#define IRONSTRUCT_COMMON_DEFS_H

#include <stdbool.h>

/**
 * @brief Standard return codes for all library operations.
 */
typedef enum {
    IRONSTRUCT_SUCCESS = 0,        /**< Operation completed successfully. */
    IRONSTRUCT_ERROR = -1,         /**< Generic internal error. */
    IRONSTRUCT_ALLOC_FAILURE = -2, /**< Memory allocation failed. */
    IRONSTRUCT_NOT_FOUND = -3,     /**< Requested item was not found. */
    IRONSTRUCT_DUPLICATE = -4      /**< Attempted to insert a duplicate item. */
} ironstruct_status_t;

/**
 * @brief Function pointer signature for freeing a user-provided element.
 */
typedef void (*ironstruct_element_destroy_fn)(void *element);

/**
 * @brief Function pointer signature for copying a user-provided element.
 *
 * @param element The element to copy.
 * @param out_copy Pointer to receive the copied element.
 * @return IRONSTRUCT_SUCCESS on success, or an error code.
 */
typedef ironstruct_status_t (*ironstruct_element_copy_fn)(const void *element, void **out_copy);

/**
 * @brief Function pointer signature for printing or displaying a user-provided element.
 */
typedef void (*ironstruct_element_show_fn)(const void *element);

/**
 * @brief Predicate callback function used for filtering/partitioning elements.
 * @param element The element to check.
 * @return true if the element satisfies the condition, false otherwise.
 */
typedef bool (*ironstruct_element_predicate_fn)(const void *element);

#endif