/**
 * @file common_defs.h
 * @brief Global definitions and error codes for IronStruct.
 */

#ifndef IRONSTRUCT_COMMON_DEFS_H
#define IRONSTRUCT_COMMON_DEFS_H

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

#endif