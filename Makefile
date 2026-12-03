CC         := gcc
CSTD 	   := -std=c11 -D_GNU_SOURCE
SRC_DIR    := src
BUILD_ROOT := build
ARGS       ?=

# ---------- Warning set ----------
WARNINGS := \
	-Wall -Wextra -Wpedantic \
	-Wformat=2 -Wformat-security -Wformat-overflow=2 -Wformat-truncation=2 \
	-Wformat-signedness \
	-Wnull-dereference -Wshadow \
	-Wcast-align -Wcast-qual -Wstrict-overflow=5 \
	-Wconversion -Wsign-conversion \
	-Wdouble-promotion -Wfloat-equal \
	-Wundef -Wwrite-strings \
	-Wpointer-arith \
	-Wswitch-enum -Wswitch-default \
	-Wuninitialized -Wmaybe-uninitialized \
	-Wredundant-decls -Wmissing-prototypes -Wmissing-declarations \
	-Wold-style-definition -Wstrict-prototypes \
	-Wvla -Wvla-larger-than=4096 \
	-Wdisabled-optimization \
	-Wlogical-op -Wduplicated-cond -Wduplicated-branches \
	-Wrestrict -Wshift-overflow=2 \
	-Wtrampolines \
	-Warray-bounds=2 \
	-Wstringop-overflow=4 -Wstringop-overread \
	-Walloc-zero -Walloc-size-larger-than=1048576 \
	-Walloca -Walloca-larger-than=4096 \
	-Wbidi-chars=any

ifdef STRICT
WARNINGS += -Werror
endif

# ---------- Hardening ----------
HARDENING := \
	-D_FORTIFY_SOURCE=3 \
	-fstack-protector-strong \
	-fstack-clash-protection \
	-fcf-protection=full \
	-fno-common \
	-fno-omit-frame-pointer \
	-fPIE \
	-ftrivial-auto-var-init=zero

OPTIMIZE := -O2 -g3 -fno-plt

SANITIZE := \
	-fsanitize=address,undefined,float-divide-by-zero \
	-fsanitize-address-use-after-scope \
	-fno-sanitize-recover=all

BASE_LDFLAGS := \
	-Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack \
	-Wl,-z,defs -Wl,-z,text \
	-Wl,--as-needed -Wl,--no-undefined \
	-Wl,--build-id=sha1 \
	-pie

# ---------- Per-config flags ----------
CFLAGS_release := $(CSTD) $(WARNINGS) $(HARDENING) $(OPTIMIZE) -DNDEBUG
CFLAGS_debug   := $(CSTD) $(WARNINGS) $(HARDENING) -O1 -g3 -DDEBUG $(SANITIZE)
CFLAGS_analyze := $(CSTD) $(WARNINGS) -O0 -g3 -fanalyzer

LDFLAGS_release := $(BASE_LDFLAGS)
LDFLAGS_debug   := $(BASE_LDFLAGS) $(SANITIZE)
LDFLAGS_analyze := $(BASE_LDFLAGS)

# ---------- Sources & per-config objects ----------
SRCS := $(shell find $(SRC_DIR) -type f -name '*.c')

OBJS_release := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/release/obj/%.o,$(SRCS))
OBJS_debug   := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/debug/obj/%.o,$(SRCS))
OBJS_analyze := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/analyze/obj/%.o,$(SRCS))

BIN_release := $(BUILD_ROOT)/release/ktul
BIN_debug   := $(BUILD_ROOT)/debug/ktul

# ---------- Targets ----------
.PHONY: all compile run run-release auto release debug analyze clean

all: compile

compile: debug

run: compile
	@echo "Running $(BIN_debug) $(ARGS)"
	@./$(BIN_debug) $(ARGS)

run-release: release
	@echo "Running $(BIN_release) $(ARGS)"
	@./$(BIN_release) $(ARGS)

auto:
	@$(MAKE) --no-print-directory clean
	-$(MAKE) --no-print-directory run
	@$(MAKE) --no-print-directory clean

release: $(BIN_release)

debug: $(BIN_debug)

analyze: $(OBJS_analyze)
	@echo "Analyzer finished (no executable produced)."

$(BIN_release): $(OBJS_release)
	@mkdir -p $(@D)
	$(CC) $^ $(LDFLAGS_release) -o $@

$(BIN_debug): $(OBJS_debug)
	@mkdir -p $(@D)
	$(CC) $^ $(LDFLAGS_debug) -o $@

$(BUILD_ROOT)/release/obj/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_release) -MMD -MP -c $< -o $@

$(BUILD_ROOT)/debug/obj/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_debug) -MMD -MP -c $< -o $@

$(BUILD_ROOT)/analyze/obj/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_analyze) -MMD -MP -c $< -o $@

-include $(wildcard $(BUILD_ROOT)/*/obj/*.d)

clean:
	@echo "Cleaning up..."
	@rm -rf $(BUILD_ROOT)