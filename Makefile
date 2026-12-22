# =====================================================================
# ktul — Makefile
#
# Two build profiles:
#   make custom   → CUSTOM: aggressive, x86-64/ARM64 specific, full hardening
#   make debian   → DEBIAN: dpkg-buildflags, portable, reproducible
#
# Other:
#   make debug    → CUSTOM + ASan/UBSan
#   make analyze  → GCC -fanalyzer (static analysis)
#   make run      → run debug binary
#   make check    → cppcheck + clang-tidy
#   make install  → install custom binary
#   make clean    → clean build/
#   make status   → show active flags
#   make help     → usage
# =====================================================================

SHELL       := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
.DEFAULT_GOAL := help
.DELETE_ON_ERROR:
MAKEFLAGS   += --no-builtin-rules --warn-undefined-variables
.SUFFIXES:

# ---------- Basic config ----------
CC         ?= gcc
SRC_DIR    := src
BUILD_ROOT := build
ARGS       ?=

CPPFLAGS   ?=
CFLAGS     ?=
LDFLAGS    ?=
STRICT     ?= 0

PREFIX     ?= /usr/local
BINDIR     ?= $(PREFIX)/bin
MANDIR     ?= $(PREFIX)/share/man/man1

# ---------- Language standard (Linux kernel compatible) ----------
CSTD       := -std=gnu11
DEFINES    := -D_GNU_SOURCE

# ---------- Architecture detection ----------
UNAME_M    := $(shell uname -m)
IS_X86_64  := $(filter x86_64,$(UNAME_M))
IS_ARM64   := $(filter aarch64 arm64,$(UNAME_M))

# ---------- Reproducibility (both profiles) ----------
REPRO := \
	-ffile-prefix-map=$(CURDIR)=. \
	-fdebug-prefix-map=$(CURDIR)=. \
	-fmacro-prefix-map=$(CURDIR)=.

# ---------- Warnings (common, safe) ----------
WARNINGS_COMMON := \
	-Wall -Wextra \
	-Wformat=2 -Wformat-security -Wformat-signedness \
	-Wnull-dereference -Wshadow \
	-Wcast-align -Wcast-qual \
	-Wwrite-strings -Wpointer-arith \
	-Wswitch-enum -Wswitch-default \
	-Wuninitialized \
	-Wmissing-prototypes -Wmissing-declarations \
	-Wold-style-definition -Wstrict-prototypes \
	-Wvla \
	-Wredundant-decls \
	-Wundef \
	-Wstringop-overflow=4 -Wstringop-overread \
	-Walloc-zero \
	-Wbidi-chars=any

# ---------- Warnings (CUSTOM, aggressive) ----------
WARNINGS_CUSTOM := \
	-Wpedantic \
	-Wformat-overflow=2 -Wformat-truncation=1 \
	-Wstrict-overflow=2 \
	-Wconversion -Wsign-conversion \
	-Wdouble-promotion -Wfloat-equal \
	-Wlogical-op -Wduplicated-cond -Wduplicated-branches \
	-Wrestrict -Wshift-overflow=2 \
	-Wtrampolines \
	-Warray-bounds=2 \
	-Walloc-size-larger-than=1048576 \
	-Walloca -Walloca-larger-than=4096 \
	-Wvla-larger-than=4096 \
	-Wstack-usage=4096 \
	-Wframe-larger-than=4096 \
	-Wdisabled-optimization \
	-Wformat-nonliteral \
	-Wmaybe-uninitialized

# ---------- Hardening (CUSTOM, per architecture) ----------
HARDENING_CUSTOM := \
	-D_FORTIFY_SOURCE=3 \
	-fstack-protector-strong \
	-fno-omit-frame-pointer \
	-fno-common \
	-fPIE \
	-ftrivial-auto-var-init=zero \
	-fstrict-flex-arrays=3

ifeq ($(IS_X86_64),x86_64)
HARDENING_CUSTOM += \
	-fstack-clash-protection \
	-fzero-call-used-regs=used-gpr \
	-fcf-protection=full
endif

ifeq ($(IS_ARM64),aarch64)
HARDENING_CUSTOM += -mbranch-protection=standard
endif

# ---------- Linker (CUSTOM) ----------
LDFLAGS_CUSTOM := \
	-Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack \
	-Wl,--as-needed -Wl,--fatal-warnings \
	-Wl,-z,defs -Wl,-z,text \
	-Wl,--no-undefined \
	-Wl,--build-id=sha1 \
	-pie

ifeq ($(IS_X86_64),x86_64)
LDFLAGS_CUSTOM += -Wl,-z,ibt,-z,shstk
endif

# ---------- Sanitizers (debug) ----------
SANITIZE := \
	-fsanitize=address,undefined,float-divide-by-zero \
	-fsanitize=bounds-strict \
	-fsanitize-address-use-after-scope \
	-fno-sanitize-recover=all

ASAN_OPTIONS  := strict_string_checks=1:\
	detect_stack_use_after_return=1:\
	check_initialization_order=1:\
	strict_init_order=1:\
	detect_invalid_pointer_pairs=2

UBSAN_OPTIONS := print_stacktrace=1:halt_on_error=1

# ---------- Optimization (CUSTOM) ----------
OPT_CUSTOM := -O2 -g -fno-plt

# =====================================================================
# CUSTOM profile
# =====================================================================
CFLAGS_custom := \
	$(CSTD) $(DEFINES) \
	$(WARNINGS_COMMON) $(WARNINGS_CUSTOM) \
	$(HARDENING_CUSTOM) \
	$(REPRO) $(OPT_CUSTOM) \
	$(CPPFLAGS) $(CFLAGS)

ifeq ($(STRICT),1)
CFLAGS_custom += -Werror
endif

LDFLAGS_custom := $(LDFLAGS_CUSTOM) $(LDFLAGS)

# CUSTOM debug (sanitizers + O1)
CFLAGS_debug := \
	$(CSTD) $(DEFINES) \
	$(WARNINGS_COMMON) $(WARNINGS_CUSTOM) \
	$(HARDENING_CUSTOM) \
	$(REPRO) -O1 -g3 -DDEBUG \
	$(SANITIZE) $(CPPFLAGS) $(CFLAGS)

LDFLAGS_debug := $(LDFLAGS_CUSTOM) $(SANITIZE) $(LDFLAGS)

# ANALYZE (static analysis, no hardening)
CFLAGS_analyze := \
	$(CSTD) $(DEFINES) \
	$(WARNINGS_COMMON) $(WARNINGS_CUSTOM) \
	-O0 -g3 -fanalyzer $(CPPFLAGS) $(CFLAGS)

LDFLAGS_analyze := -Wl,-z,relro -Wl,-z,now $(LDFLAGS)

# =====================================================================
# DEBIAN profile
# =====================================================================
HAVE_DPKG_BUILDFLAGS := $(shell command -v dpkg-buildflags >/dev/null 2>&1 && echo yes)

ifeq ($(HAVE_DPKG_BUILDFLAGS),yes)
  DEB_CFLAGS   := $(shell dpkg-buildflags --get CFLAGS)
  DEB_CPPFLAGS := $(shell dpkg-buildflags --get CPPFLAGS)
  DEB_LDFLAGS  := $(shell dpkg-buildflags --get LDFLAGS)
else
  # minimal fallback if dpkg-buildflags is not available
  DEB_CFLAGS   := -O2 -g
  DEB_CPPFLAGS := -D_FORTIFY_SOURCE=2
  DEB_LDFLAGS  := -Wl,-z,relro -Wl,-z,now
endif

# No -Werror on Debian (avoid breaking builds on newer toolchains)
WARNINGS_DEBIAN := \
	-Wall -Wextra \
	-Wformat=2

CFLAGS_debian := \
	$(CSTD) $(DEFINES) \
	$(WARNINGS_DEBIAN) \
	$(DEB_CPPFLAGS) $(DEB_CFLAGS) \
	$(REPRO) \
	$(CPPFLAGS)

LDFLAGS_debian := $(DEB_LDFLAGS) $(LDFLAGS)

# =====================================================================
# Sources & objects
# =====================================================================
SRCS := $(sort $(shell find $(SRC_DIR) -type f -name '*.c' 2>/dev/null || true))
ifeq ($(strip $(SRCS)),)
$(error No .c files found under $(SRC_DIR)/)
endif

OBJS_custom  := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/custom/obj/%.o,$(SRCS))
OBJS_debug   := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/debug/obj/%.o,$(SRCS))
OBJS_analyze := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/analyze/obj/%.o,$(SRCS))
OBJS_debian  := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/debian/obj/%.o,$(SRCS))

BIN_custom := $(BUILD_ROOT)/custom/ktul
BIN_debug  := $(BUILD_ROOT)/debug/ktul
BIN_debian := $(BUILD_ROOT)/debian/ktul

# =====================================================================
# Targets
# =====================================================================
.PHONY: help custom debug analyze debian
.PHONY: run run-custom install install-debian
.PHONY: clean distclean format
.PHONY: check check-cppcheck check-clang-tidy check-all
.PHONY: status

help:
	@echo "ktul build profiles:"
	@echo ""
	@echo "  make custom          CUSTOM (aggressive, x86-64/ARM64 specific)"
	@echo "  make debug           CUSTOM + ASan/UBSan"
	@echo "  make analyze         GCC -fanalyzer"
	@echo "  make debian          DEBIAN (dpkg-buildflags, reproducible)"
	@echo ""
	@echo "  make run             run debug binary"
	@echo "  make run-custom      run custom binary"
	@echo "  make install         install to /usr/local (custom)"
	@echo "  make install-debian  install with DESTDIR (debian)"
	@echo ""
	@echo "  make check           cppcheck + clang-tidy"
	@echo "  make clean           clean build/"
	@echo "  make distclean       build/ + debian artifacts"
	@echo "  make format          apply clang-format"
	@echo "  make status          show active flags"
	@echo ""
	@echo "Options:"
	@echo "  STRICT=1             add -Werror to custom"
	@echo "  ARGS='...'           run arguments"
	@echo "  PREFIX=/usr          installation prefix"
	@echo ""
	@echo "Debian packaging: debian/rules should call make debian."

# ---------- Build ----------
custom:  $(BIN_custom)
debug:   $(BIN_debug)
debian:  $(BIN_debian)

analyze: $(OBJS_analyze)
	@echo "==> Analyzer finished (no binary produced)."

# ---------- Link ----------
$(BIN_custom): $(OBJS_custom)
	@mkdir -p $(@D)
	$(CC) $^ $(LDFLAGS_custom) -o $@

$(BIN_debug): $(OBJS_debug)
	@mkdir -p $(@D)
	$(CC) $^ $(LDFLAGS_debug) -o $@

$(BIN_debian): $(OBJS_debian)
	@mkdir -p $(@D)
	$(CC) $^ $(LDFLAGS_debian) -o $@

# ---------- Compile ----------
$(BUILD_ROOT)/custom/obj/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_custom) -MMD -MP -c $< -o $@

$(BUILD_ROOT)/debug/obj/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_debug) -MMD -MP -c $< -o $@

$(BUILD_ROOT)/analyze/obj/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_analyze) -MMD -MP -c $< -o $@

$(BUILD_ROOT)/debian/obj/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_debian) -MMD -MP -c $< -o $@

-include $(wildcard $(BUILD_ROOT)/*/obj/*.d)

# ---------- Run ----------
run: debug
	@echo "==> $(BIN_debug) $(ARGS)"
	@ASAN_OPTIONS="$(ASAN_OPTIONS)" \
	 UBSAN_OPTIONS="$(UBSAN_OPTIONS)" \
	 ./$(BIN_debug) $(ARGS)

run-custom: custom
	@echo "==> $(BIN_custom) $(ARGS)"
	@./$(BIN_custom) $(ARGS)

# ---------- Install ----------
install: custom
	install -d "$(DESTDIR)$(BINDIR)"
	install -m 0755 $(BIN_custom) "$(DESTDIR)$(BINDIR)/ktul"
	@if [ -f man/ktul.1 ]; then \
	  install -d "$(DESTDIR)$(MANDIR)"; \
	  install -m 0644 man/ktul.1 "$(DESTDIR)$(MANDIR)/ktul.1"; \
	fi

install-debian: debian
	install -d "$(DESTDIR)$(BINDIR)"
	install -m 0755 $(BIN_debian) "$(DESTDIR)$(BINDIR)/ktul"
	@if [ -f man/ktul.1 ]; then \
	  install -d "$(DESTDIR)$(MANDIR)"; \
	  install -m 0644 man/ktul.1 "$(DESTDIR)$(MANDIR)/ktul.1"; \
	fi

# ---------- Clean ----------
clean:
	@echo "==> Cleaning build/..."
	@rm -rf $(BUILD_ROOT)

distclean: clean
	@echo "==> Cleaning debian artifacts..."
	@rm -f ../ktul_*.deb ../ktul_*.dsc ../ktul_*.tar.* \
	       ../ktul_*.changes ../ktul_*.buildinfo

# ---------- Format ----------
format:
	@echo "==> Formatting..."
	@clang-format -i $$(find $(SRC_DIR) -type f \( -name '*.c' -o -name '*.h' \))

# ---------- Static analysis ----------
check: check-cppcheck check-clang-tidy

check-cppcheck:
	@command -v cppcheck >/dev/null || { echo "ERROR: cppcheck not found"; exit 1; }
	@echo "==> cppcheck..."
	cppcheck --enable=all --inconclusive --std=c11 \
	         --suppress=missingIncludeSystem \
	         --suppress=checkersReport \
	         --error-exitcode=1 \
	         $(SRC_DIR)

check-clang-tidy:
	@command -v clang-tidy >/dev/null || { echo "ERROR: clang-tidy not found"; exit 1; }
	@echo "==> clang-tidy..."
	@for f in $(SRCS); do \
	  echo "  -> $${f}"; \
	  clang-tidy "$${f}" -- $(CSTD) $(DEFINES) -Iinclude || exit 1; \
	done

check-all: check
	@echo "==> sparse (optional)..."
	@command -v sparse >/dev/null && sparse $(SRCS) \
	  || echo "  sparse not installed, skipping"

# ---------- Status ----------
status:
	@echo "CC              = $(CC)"
	@echo "Arch            = $(UNAME_M)"
	@echo "x86-64          = $(IS_X86_64)"
	@echo "arm64           = $(IS_ARM64)"
	@echo "dpkg-buildflags = $(HAVE_DPKG_BUILDFLAGS)"
	@echo "Sources         = $(words $(SRCS)) files"
	@echo ""
	@echo "=== CUSTOM CFLAGS ==="
	@echo "$(CFLAGS_custom)"
	@echo ""
	@echo "=== DEBIAN CFLAGS ==="
	@echo "$(CFLAGS_debian)"
	@echo ""
	@echo "=== CUSTOM LDFLAGS ==="
	@echo "$(LDFLAGS_custom)"
	@echo ""
	@echo "=== DEBIAN LDFLAGS ==="
	@echo "$(LDFLAGS_debian)"