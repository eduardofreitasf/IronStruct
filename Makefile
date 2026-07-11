CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -Wshadow -Wpointer-arith -Wstrict-prototypes -Werror -std=c11 -Iinclude -Isrc
DEBUG_FLAGS = -g3 -O0 -fsanitize=address,undefined
RELEASE_FLAGS = -O3 -DNDEBUG

# Directories
SRC_DIR = src
INC_DIR = include
BUILD_DIR = build
BIN_DIR = bin
DOC_DIR = docs

SRCS = $(SRC_DIR)/utils.c
OBJS = $(BUILD_DIR)/utils.o

# Targets
.PHONY: all debug release test clean

all: debug

debug: CFLAGS += $(DEBUG_FLAGS)
debug: $(BIN_DIR)/test_runner
	@echo "Debug build complete with AddressSanitizer."

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN_DIR)/test_runner: $(OBJS) tests/test_runner.c
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $(OBJS) tests/test_runner.c -o $(BIN_DIR)/test_runner

test: debug
	@echo "Running tests..."
	./$(BIN_DIR)/test_runner

memcheck: CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -g3 -O0 -Iinclude -Isrc # Valgrind conflicts with ASan flags
memcheck: clean-objs $(BIN_DIR)/test_runner
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $(OBJS) tests/test_runner.c -o $(BIN_DIR)/test_runner
	valgrind --leak-check=full --show-leak-kinds=all ./$(BIN_DIR)/test_runner

.PHONY: clean-objs
clean-objs:
	rm -rf $(BUILD_DIR)/*.o $(BIN_DIR)/test_runner

.PHONY: docs clean-docs

docs:
	@echo "Generating API documentation with Doxygen..."
	doxygen $(DOC_DIR)/Doxyfile
	@echo "Documentation generated. Open '$(DOC_DIR)/html/index.html' in your browser."

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) $(DOC_DIR)/html
