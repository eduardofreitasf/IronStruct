#ifndef IRONSTRUCT_INTERNAL_DEFS_H
#define IRONSTRUCT_INTERNAL_DEFS_H

#include <assert.h>

// Compile-time engineering guards
#define IRONSTRUCT_UNUSED(x) (void)(x)

// Advanced debug assertion macro that compiles out in release mode
#ifdef NDEBUG
#define IRONSTRUCT_ASSERT(expr) ((void)0)
#else
#define IRONSTRUCT_ASSERT(expr) assert(expr)
#endif

// Shared math or bitwise macros used across trees/hash tables
#define IRONSTRUCT_MAX(a, b) ((a) > (b) ? (a) : (b))
#define IRONSTRUCT_MIN(a, b) ((a) < (b) ? (a) : (b))

#endif