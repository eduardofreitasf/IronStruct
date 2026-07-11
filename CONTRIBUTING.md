# Contributing to IronStruct

Thank you for your interest in contributing! This document covers the conventions and workflow you should follow to keep the codebase consistent.

## Prerequisites

- GCC 7+ (or another C11-compliant compiler)
- GNU Make 4.0+
- Familiarity with the project layout described in [ARCHITECTURE.md](ARCHITECTURE.md)

## Getting Started

```sh
git clone https://github.com/eduardofreitasf/IronStruct.git
cd IronStruct
make              # debug build (ASan/UBSan enabled)
make test         # run all test suites
make smoke        # run the environment smoke test
make memcheck     # run Valgrind checks
make coverage     # generate code coverage report
make format-check # verify source code styling
```

## Workflow

1. **Open an issue** before starting significant work — discuss the design first.
2. **Create a branch** from `main` using a descriptive name:
   ```sh
   git checkout -b feat/dynamic-array
   git checkout -b fix/vec-overflow-edge-case
   ```
3. **Write your code** following the conventions below.
4. **Add or update tests** in `tests/test_<module>.c`.
5. **Verify everything passes** before opening a pull request:
   ```sh
   make format-check
   make test
   make smoke
   make memcheck
   ```
6. **Open a pull request** against `main` with a clear description of what and why.

## Code Conventions

### Style

- **Standard**: C11 (`-std=c11`)
- **Indentation**: 4 spaces, no tabs
- **Braces**: opening brace on the same line for control flow, on a new line for function definitions (K&R style for functions):
  ```c
  // Control flow
  if (condition) {
      do_something();
  }

  // Function definition
  int foo(int x)
  {
      return x + 1;
  }
  ```
- **Line length**: keep lines under ~100 characters where possible

### Naming

| Scope | Pattern | Example |
|-------|---------|---------|
| Public functions | `ironstruct_<module>_<verb>` | `ironstruct_vec_push` |
| Internal functions | `ironstruct_internal_<verb>` | `ironstruct_internal_malloc` |
| Public macros / constants | `IRONSTRUCT_<NAME>` | `IRONSTRUCT_SUCCESS` |
| Types / enums | `ironstruct_<name>_t` | `ironstruct_status_t` |

### Error Handling

All fallible public functions must return `ironstruct_status_t`. Do not use `errno`, `exit()`, or `abort()` in library code. Reserve `IRONSTRUCT_ASSERT` for internal invariant checking that should only fire in debug builds.

### Headers

- Public API headers go in `include/ironstruct/`.
- Internal headers stay in `src/` and must **never** be included by consumers.
- Use `#ifndef` include guards — see existing headers for the exact naming pattern.

## Testing

Each module gets its own test file in `tests/test_<module>.c` using [acutest](https://github.com/mity/acutest). Cover at minimum:

- **Normal cases** — typical inputs with expected outputs
- **Boundary/edge cases** — zero, one, maximum
- **Error paths** — operations that must fail cleanly

Run a single suite during development:
```sh
make run TEST=test_<module>
```

All tests are compiled with `-fsanitize=address,undefined`. A clean run under the sanitizers is a hard requirement.

## Documentation

Public API functions in `include/ironstruct/` must be documented with Doxygen-style comments. Internal functions in `src/` do not need Doxygen, but should have a short comment explaining non-obvious logic.

### Public header (Doxygen required)

```c
/**
 * @brief Pushes an item onto the end of the vector.
 *
 * @param vec  Pointer to an initialised vector. Must not be NULL.
 * @param item The item to append.
 * @return IRONSTRUCT_SUCCESS on success.
 * @return IRONSTRUCT_ALLOC_FAILURE if the internal buffer could not grow.
 */
ironstruct_status_t ironstruct_vec_push(ironstruct_vec_t *vec, void *item);
```

### Internal source (plain comment is fine)

```c
// Round up to the next power of two — used for growth factor calculations.
size_t ironstruct_internal_next_pow2(size_t n);
```

To preview the generated output locally:

```sh
make docs
# Open docs/html/index.html
```

## Commit Messages

Follow the [Conventional Commits](https://www.conventionalcommits.org/) format:

```
<type>(<scope>): <short description>

[optional body]
```

Common types: `feat`, `fix`, `refactor`, `test`, `docs`, `chore`.

Examples:
```
feat(vec): add ironstruct_vec_pop function
fix(utils): handle next_pow2 overflow on 32-bit targets
test(vec): add boundary cases for capacity growth
docs(arch): document memory ownership rules
```

## License

By contributing, you agree that your contributions will be licensed under the [MIT License](LICENSE).
