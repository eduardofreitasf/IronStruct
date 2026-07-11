# IronStruct

A library of generic, well-tested data structures written in C11.

IronStruct is designed to be readable, portable, and correct. Every data structure is built on a consistent internal foundation, verified with [acutest](https://github.com/mity/acutest), and guarded by AddressSanitizer and UBSan in debug mode.

## Features

- Pure C11, no external runtime dependencies
- Consistent `ironstruct_status_t` error-return convention across all APIs
- Debug builds with AddressSanitizer + UndefinedBehaviorSanitizer
- Per-module acutest test suites, auto-discovered by the build system
- Doxygen-ready documentation

## Requirements

### Required

| Tool | Min. version | Purpose |
|------|-------------|---------|
| GCC (or Clang) | GCC 7+ / Clang 6+ | C11-compliant compiler |
| GNU Make | 4.0+ | Build system |

### Optional

| Tool | Min. version | Purpose | Install (Debian/Ubuntu) |
|------|-------------|---------|------------------------|
| clang-format | 14+ | `make format` / `make format-check` | `sudo apt install clang-format` |
| Doxygen | 1.9+ | `make docs` | `sudo apt install doxygen` |
| Graphviz | 2.40+ | Call graphs and diagrams in `make docs` | `sudo apt install graphviz` |
| Valgrind | 3.15+ | `make memcheck` / `make memcheck-one` | `sudo apt install valgrind` |
| lcov | 1.14+ | `make coverage` (HTML coverage report) | `sudo apt install lcov` |

> [!NOTE]
> [acutest](https://github.com/mity/acutest) is **vendored** as `tests/acutest.h` — no installation needed.

## Building

```sh
# Debug build (AddressSanitizer + UBSan enabled) — default
make

# Release build (optimized, assertions disabled)
make release
```

Compiled objects are placed in `build/` and test binaries in `bin/`.

## Running Tests

```sh
# Build and run all acutest test suites (ASan + UBSan enabled)
make test

# Run a single suite
make run TEST=test_utils

# Run the environment smoke test (no acutest)
make smoke

# Run Valgrind leak and uninitialized memory checks
make memcheck

# Run tests and generate HTML code coverage reports
make coverage
```

## Generating Documentation

```sh
make docs
# Open docs/html/index.html in your browser
```

## Project Layout

```
IronStruct/
├── include/ironstruct/   # Public API headers
├── src/                  # Library implementation
├── tests/                # Test suites (acutest) + smoke test
├── docs/                 # Doxygen configuration and output
├── build/                # Compiled object files (debug/, release/, memcheck/, coverage/)
├── bin/                  # Test binaries (test_* executable files)
└── coverage/             # Generated coverage reports (html/)
```

See [ARCHITECTURE.md](ARCHITECTURE.md) for a detailed breakdown of the internal design.

## Contributing

Contributions are welcome. Please read [CONTRIBUTING.md](CONTRIBUTING.md) for the workflow, code style, testing requirements, documentation conventions, and commit message format before opening a pull request.

## License

MIT © 2026 Eduardo Fernandes. See [LICENSE](LICENSE).
