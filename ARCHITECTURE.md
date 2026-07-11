# Architecture

## Overview

IronStruct is organized into three distinct layers: the **public API**, the **internal implementation**, and the **test suite**. This separation keeps consumer-facing contracts stable and decoupled from implementation details.

```
┌──────────────────────────────────────────────────┐
│                   Consumer Code                  │
└────────────────────────┬─────────────────────────┘
                         │ #include <ironstruct/...>
┌────────────────────────▼─────────────────────────┐
│            Public API  (include/)                │
│  ironstruct/common_defs.h   — status codes       │
│  ironstruct/<structure>.h   — per-module API     │
└────────────────────────┬─────────────────────────┘
                         │
┌────────────────────────▼─────────────────────────┐
│           Internal Layer  (src/)                 │
│  internal_defs.h  — macros, assertions           │
│  utils.h / utils.c — shared allocator, math      │
│  <structure>.c    — per-module implementation    │
└──────────────────────────────────────────────────┘
```

## Directory Reference

| Path | Purpose |
|------|---------|
| `include/ironstruct/` | **Public headers only.** Consumers include from here. Never expose `src/` headers. |
| `include/ironstruct/common_defs.h` | Shared `ironstruct_status_t` enum used as the return type of every fallible API. |
| `src/internal_defs.h` | Internal-only macros: `IRONSTRUCT_ASSERT`, `IRONSTRUCT_MAX/MIN`, `IRONSTRUCT_UNUSED`. Never installed or included by consumers. |
| `src/utils.h` / `src/utils.c` | Shared internal utilities: `ironstruct_internal_malloc`, `ironstruct_internal_next_pow2`. |
| `src/<structure>.h` / `.c` | Per-data-structure implementation files. |
| `tests/acutest.h` | Header-only test framework. Single-file drop-in. |
| `tests/test_<module>.c` | One acutest file per module. Auto-discovered by the Makefile. |
| `tests/test_runner.c` | Standalone smoke test with its own `main()`. Validates the build environment. |
| `build/` | Generated `.o` files, separated by build mode (`debug/`, `release/`, `memcheck/`, `coverage/`). |
| `bin/` | Generated test binaries (including subdirectories for `memcheck/` and `coverage/`). |
| `coverage/` | Generated coverage reports, containing the raw `coverage.info` file and the `html/` directory. |
| `docs/` | Doxygen configuration and generated HTML. |

## Design Conventions

### Error Handling

Every fallible public function returns `ironstruct_status_t`. Callers are expected to check return values. Internal utilities (`ironstruct_internal_*`) may return `NULL` or `0` on failure and are not part of the public API.

```c
// ✅ Correct consumer usage
ironstruct_status_t rc = ironstruct_vec_push(&vec, item);
if (rc != IRONSTRUCT_SUCCESS) { /* handle */ }
```

### Naming Convention

| Scope | Prefix | Example |
|-------|--------|---------|
| Public API | `ironstruct_` | `ironstruct_vec_push` |
| Internal utilities | `ironstruct_internal_` | `ironstruct_internal_malloc` |
| Internal macros | `IRONSTRUCT_` | `IRONSTRUCT_ASSERT` |

### Memory Ownership

All data structures that allocate heap memory expose explicit `_create` / `_destroy` pairs. The caller owns the struct and is responsible for calling `_destroy`. IronStruct never holds references to caller-owned data beyond the scope of an operation unless documented otherwise.

### Header Guards

All headers use `#ifndef` guards following the pattern `IRONSTRUCT_<FILENAME>_H`.

## Testing Strategy

Each module has a dedicated `tests/test_<module>.c` file using [acutest](https://github.com/mity/acutest). Tests are structured around three categories:

- **Normal cases** — typical, expected input/output
- **Boundary/edge cases** — zero, one, maximum values
- **Error path cases** — operations that must fail gracefully (e.g., allocating 0 bytes)

The environment smoke test (`tests/test_runner.c`) verifies that the build toolchain, sanitizers, and core macros work correctly before any module tests run.

## Adding a New Data Structure

1. Create `include/ironstruct/<name>.h` with the public API.
2. Create `src/<name>.c` with the implementation. Include `internal_defs.h` and `utils.h` as needed.
3. Create `tests/test_<name>.c` with an acutest suite.
4. The Makefile will auto-discover both `src/<name>.c` and `tests/test_<name>.c` — no changes needed.
