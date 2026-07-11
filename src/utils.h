#ifndef CDS_UTILS_H
#define CDS_UTILS_H

#include "ironstruct/common_defs.h"
#include <stddef.h>

// Safe malloc wrapper that can centralize error logging or telemetry
void *ironstruct_internal_malloc(size_t size);

// Next power of two (incredibly useful for resizing Hash Tables and Dynamic Arrays)
size_t ironstruct_internal_next_pow2(size_t n);

#endif