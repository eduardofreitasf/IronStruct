#include "utils.h"
#include "internal_defs.h"
#include <stdlib.h>

void *ironstruct_internal_malloc(size_t size)
{
    if (size == 0)
        return NULL;
    void *ptr = malloc(size);
    // You could handle centralized logging here if an allocation fails
    return ptr;
}

size_t ironstruct_internal_next_pow2(size_t n)
{
    if (n == 0)
        return 1;
    n--;
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
#if UINTPTR_MAX == 0xffffffffffffffffUL  // If 64-bit
    n |= n >> 32;
#endif
    return n + 1;
}
