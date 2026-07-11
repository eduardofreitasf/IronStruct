# ==============================================================================
# IronStruct - C Data Structures Library
# ==============================================================================

CC      = gcc
CFLAGS  = -Wall -Wextra -Wpedantic -Wshadow -Wpointer-arith -Wstrict-prototypes \
           -Werror -std=c11 -Iinclude -Isrc -I$(TEST_DIR)

DEBUG_FLAGS    = -g3 -O0 -fsanitize=address,undefined
RELEASE_FLAGS  = -O3 -DNDEBUG
# Valgrind-compatible build: debug symbols, no sanitizers (ASan and Valgrind conflict)
MEMCHECK_FLAGS = -g3 -O0

# ------------------------------------------------------------------------------
# Directories
# ------------------------------------------------------------------------------
SRC_DIR   = src
INC_DIR   = include
BUILD_DIR = build
BIN_DIR   = bin
DOC_DIR   = docs
TEST_DIR  = tests

# ------------------------------------------------------------------------------
# Sources (auto-discovered)
# ------------------------------------------------------------------------------
SRCS         = $(wildcard $(SRC_DIR)/*.c)
DEBUG_OBJS   = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/debug/%.o, $(SRCS))
RELEASE_OBJS = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/release/%.o, $(SRCS))

# Acutest test suites: tests/test_*.c (excluding test_runner.c)
TEST_SRCS = $(filter-out $(TEST_DIR)/test_runner.c, $(wildcard $(TEST_DIR)/test_*.c))
TEST_BINS = $(patsubst $(TEST_DIR)/%.c, $(BIN_DIR)/%, $(TEST_SRCS))

# Valgrind memcheck — separate build dir to avoid mixing with ASan objects
MEMCHECK_BUILD_DIR = $(BUILD_DIR)/memcheck
MEMCHECK_BIN_DIR   = $(BIN_DIR)/memcheck
MEMCHECK_OBJS      = $(patsubst $(SRC_DIR)/%.c, $(MEMCHECK_BUILD_DIR)/%.o, $(SRCS))
MEMCHECK_BINS      = $(patsubst $(TEST_DIR)/%.c, $(MEMCHECK_BIN_DIR)/%, $(TEST_SRCS))
VALGRIND           = valgrind --tool=memcheck --leak-check=full \
                              --track-origins=yes --error-exitcode=1 --quiet

# Coverage (gcov + lcov + genhtml) — sanitizer-free, unoptimised for accurate data
COVERAGE_FLAGS     = -g3 -O0 --coverage
COVERAGE_BUILD_DIR = $(BUILD_DIR)/coverage
COVERAGE_BIN_DIR   = $(BIN_DIR)/coverage
COVERAGE_OBJS      = $(patsubst $(SRC_DIR)/%.c, $(COVERAGE_BUILD_DIR)/%.o, $(SRCS))
COVERAGE_BINS      = $(patsubst $(TEST_DIR)/%.c, $(COVERAGE_BIN_DIR)/%, $(TEST_SRCS))
COVERAGE_DIR       = coverage

# ==============================================================================
# Targets
# ==============================================================================
.PHONY: all debug release test smoke memcheck memcheck-one coverage clean-coverage docs format format-check clean clean-objs clean-docs

all: debug

# ------------------------------------------------------------------------------
# Build modes — each mode compiles into its own directory so switching modes
# always triggers a correct recompile without needing 'make clean'.
# ------------------------------------------------------------------------------
debug: $(DEBUG_OBJS)
	@echo "========================================"
	@echo " Debug Build"
	@echo "========================================"
	@echo "Build complete."

release: $(RELEASE_OBJS)
	@echo "========================================"
	@echo " Release Build"
	@echo "========================================"
	@echo "Build complete."

# ------------------------------------------------------------------------------
# Compile library objects (mode-specific dirs)
# ------------------------------------------------------------------------------
$(BUILD_DIR)/debug/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)/debug
	$(CC) $(CFLAGS) $(DEBUG_FLAGS) -c $< -o $@

$(BUILD_DIR)/release/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)/release
	$(CC) $(CFLAGS) $(RELEASE_FLAGS) -c $< -o $@

# ------------------------------------------------------------------------------
# Build individual acutest test binaries (always debug-mode objects)
# ------------------------------------------------------------------------------
$(BIN_DIR)/test_%: $(TEST_DIR)/test_%.c $(DEBUG_OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $(DEBUG_FLAGS) $(DEBUG_OBJS) $< -o $@

# ------------------------------------------------------------------------------
# Run all acutest test suites
# ------------------------------------------------------------------------------
test: $(DEBUG_OBJS) $(TEST_BINS)
	@echo "========================================"
	@echo " Running Test Suites"
	@echo "========================================"
	@failed=0; \
	for bin in $(TEST_BINS); do \
		echo ""; \
		echo "--- $$bin ---"; \
		./$$bin || failed=$$((failed + 1)); \
	done; \
	echo ""; \
	if [ $$failed -eq 0 ]; then \
		echo "All test suites passed. ✅"; \
	else \
		echo "$$failed test suite(s) FAILED. ❌"; \
		exit 1; \
	fi

# Run a single test suite by name: make run TEST=test_utils
run: $(DEBUG_OBJS) $(BIN_DIR)/$(TEST)
	@./$(BIN_DIR)/$(TEST)

# ------------------------------------------------------------------------------
# Smoke test (manual environment sanity check, no acutest)
# ------------------------------------------------------------------------------
smoke: $(DEBUG_OBJS) $(BIN_DIR)/test_runner
	@echo "========================================"
	@echo " Smoke Test"
	@echo "========================================"
	@./$(BIN_DIR)/test_runner

$(BIN_DIR)/test_runner: $(TEST_DIR)/test_runner.c $(DEBUG_OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $(DEBUG_FLAGS) $(DEBUG_OBJS) $< -o $@

# ------------------------------------------------------------------------------
# Valgrind memcheck (sanitizer-free build)
# ------------------------------------------------------------------------------
$(MEMCHECK_BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(MEMCHECK_BUILD_DIR)
	$(CC) $(CFLAGS) $(MEMCHECK_FLAGS) -c $< -o $@

$(MEMCHECK_BIN_DIR)/test_%: $(TEST_DIR)/test_%.c $(MEMCHECK_OBJS)
	@mkdir -p $(MEMCHECK_BIN_DIR)
	$(CC) $(CFLAGS) $(MEMCHECK_FLAGS) $(MEMCHECK_OBJS) $< -o $@

memcheck: $(MEMCHECK_BINS)
	@echo "========================================"
	@echo " Valgrind Memcheck"
	@echo "========================================"
	@failed=0; \
	for bin in $(MEMCHECK_BINS); do \
		echo ""; \
		echo "--- $$bin ---"; \
		$(VALGRIND) ./$$bin || failed=$$((failed + 1)); \
	done; \
	echo ""; \
	if [ $$failed -eq 0 ]; then \
		echo "No memory errors detected. ✅"; \
	else \
		echo "$$failed suite(s) reported memory errors. ❌"; \
		exit 1; \
	fi

# Run memcheck on a single suite: make memcheck-one TEST=test_utils
memcheck-one: $(MEMCHECK_BIN_DIR)/$(TEST)
	@$(VALGRIND) ./$(MEMCHECK_BIN_DIR)/$(TEST)

# ------------------------------------------------------------------------------
# Coverage (gcov + lcov + genhtml)
# ------------------------------------------------------------------------------
$(COVERAGE_BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(COVERAGE_BUILD_DIR)
	$(CC) $(CFLAGS) $(COVERAGE_FLAGS) -c $< -o $@

$(COVERAGE_BIN_DIR)/test_%: $(TEST_DIR)/test_%.c $(COVERAGE_OBJS)
	@mkdir -p $(COVERAGE_BIN_DIR)
	$(CC) $(CFLAGS) $(COVERAGE_FLAGS) $(COVERAGE_OBJS) $< -o $@

coverage: $(COVERAGE_BINS)
	@echo "========================================"
	@echo " Coverage Report"
	@echo "========================================"
	@echo "Running test suites with coverage instrumentation..."
	@for bin in $(COVERAGE_BINS); do ./$$bin --no-summary; done
	@mkdir -p $(COVERAGE_DIR)
	@lcov --quiet --capture \
	      --directory $(COVERAGE_BUILD_DIR) \
	      --output-file $(COVERAGE_DIR)/coverage.info
	@lcov --quiet --remove $(COVERAGE_DIR)/coverage.info \
	      '*tests/*' '*include/*' \
	      --output-file $(COVERAGE_DIR)/coverage.info \
	      --ignore-errors unused || \
	 lcov --quiet --remove $(COVERAGE_DIR)/coverage.info \
	      '*tests/*' '*include/*' \
	      --output-file $(COVERAGE_DIR)/coverage.info
	@genhtml --quiet $(COVERAGE_DIR)/coverage.info \
	         --output-directory $(COVERAGE_DIR)/html \
	         --ignore-errors unused || \
	 genhtml --quiet $(COVERAGE_DIR)/coverage.info \
	         --output-directory $(COVERAGE_DIR)/html
	@echo "Done."
	@echo "Open '$(COVERAGE_DIR)/html/index.html' in your browser."

clean-coverage:
	rm -rf $(COVERAGE_BUILD_DIR) $(COVERAGE_BIN_DIR) $(COVERAGE_DIR)

# ------------------------------------------------------------------------------
# Documentation
# ------------------------------------------------------------------------------
docs:
	@echo "========================================"
	@echo " Generating Documentation"
	@echo "========================================"
	@doxygen $(DOC_DIR)/Doxyfile
	@echo "Done."
	@echo "Open '$(DOC_DIR)/html/index.html' in your browser."

# ------------------------------------------------------------------------------
# Formatting
# ------------------------------------------------------------------------------
FMT_SRCS = $(wildcard $(SRC_DIR)/*.c $(SRC_DIR)/*.h) \
           $(wildcard $(INC_DIR)/ironstruct/*.h) \
           $(wildcard $(TEST_DIR)/*.c)

format:
	@echo "========================================"
	@echo " Formatting Source Files"
	@echo "========================================"
	@clang-format -i $(FMT_SRCS)
	@echo "Done."

format-check:
	@echo "========================================"
	@echo " Checking Formatting"
	@echo "========================================"
	@clang-format --dry-run --Werror $(FMT_SRCS)
	@echo "All files are properly formatted."

# ------------------------------------------------------------------------------
# Cleanup
# ------------------------------------------------------------------------------
clean-docs:
	rm -rf $(DOC_DIR)/html

clean-objs:
	rm -rf $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) $(COVERAGE_DIR) $(DOC_DIR)/html

