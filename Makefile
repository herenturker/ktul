.PHONY: all clean compile run auto

BUILD_DIR := build
COMPILER := gcc
COMPILER_FLAGS := -Wall -Wextra -O2 -fsanitize=address -g
SOURCE_FILES := $(shell find src -name '*.c')
ARGS ?=

all: compile

compile:
	@echo "Compiling the project..."
	@mkdir -p $(BUILD_DIR)
	@$(COMPILER) $(COMPILER_FLAGS) -o $(BUILD_DIR)/ktul $(SOURCE_FILES)

run: compile
	@echo "Running the program..."
	@./$(BUILD_DIR)/ktul $(ARGS)

clean:
	@echo "Cleaning up..."
	@rm -rf $(BUILD_DIR)

auto:
	@echo "Running auto build..."
	@$(MAKE) --no-print-directory clean
	-$(MAKE) --no-print-directory run
	@$(MAKE) --no-print-directory clean
