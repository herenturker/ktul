# =====================================================================
# ktul — Makefile
#
# Build profiles : custom, debug, analyze, debian
# Quality        : test, valgrind, coverage, audit, repro, ci
# Static checks  : check, check-cert, check-misra, check-security,
#                  check-hardening, check-sparse
# Tooling        : format, doctor, sbom, status, clean, distclean
# =====================================================================

SHELL         := /bin/bash
.SHELLFLAGS   := -eu -o pipefail -c
.DEFAULT_GOAL := help
.DELETE_ON_ERROR:
MAKEFLAGS     += --no-builtin-rules --warn-undefined-variables
.SUFFIXES:
.SECONDARY:

# ---------- Configuration ----------
CC         ?= gcc
SRC_DIR    := src
BUILD_ROOT ?= build
ARGS       ?=
DESTDIR    ?=

CPPFLAGS   ?=
CFLAGS     ?=
LDFLAGS    ?=
STRICT     ?= 0

PREFIX     ?= /usr/local
BINDIR     ?= $(PREFIX)/bin
MANDIR     ?= $(PREFIX)/share/man/man1

CSTD       := -std=gnu11
DEFINES    := -D_GNU_SOURCE

# ---------- Version ----------
VERSION    ?= $(shell git describe --tags --always --dirty 2>/dev/null || echo unknown)
GIT_SHA    ?= $(shell git rev-parse --short HEAD 2>/dev/null || echo unknown)

# --- SOURCE_DATE_EPOCH (reproducible) ---
ifndef SOURCE_DATE_EPOCH
  SOURCE_DATE_EPOCH := $(shell git log -1 --pretty=%ct 2>/dev/null || date +%s)
endif
export SOURCE_DATE_EPOCH

# --- Build timestamp from SOURCE_DATE_EPOCH (not __DATE__) ---
BUILD_DATE      := $(shell date -u -d @$(SOURCE_DATE_EPOCH) +%Y-%m-%d 2>/dev/null || echo unknown)
BUILD_TIMESTAMP := $(shell date -u -d @$(SOURCE_DATE_EPOCH) +%Y-%m-%dT%H:%M:%SZ 2>/dev/null || echo unknown)

DEFINES += \
	-DKTUL_VERSION=\"$(VERSION)\" \
	-DKTUL_GIT_SHA=\"$(GIT_SHA)\" \
	-DKTUL_BUILD_DATE=\"$(BUILD_DATE)\" \
	-DKTUL_BUILD_TIMESTAMP=\"$(BUILD_TIMESTAMP)\"

REPRO := \
	-ffile-prefix-map=$(CURDIR)=. \
	-fdebug-prefix-map=$(CURDIR)=. \
	-fmacro-prefix-map=$(CURDIR)=.

# ---------- Architecture detection ----------
UNAME_M    := $(shell uname -m)
IS_X86_64  := $(filter x86_64,$(UNAME_M))
IS_ARM64   := $(filter aarch64 arm64,$(UNAME_M))

# ---------- Warnings (common) ----------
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
	-Wdate-time \
	-Wstringop-overflow=4 -Wstringop-overread \
	-Walloc-zero \
	-Wbidi-chars=any

# ---------- Warnings (custom) ----------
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

# ---------- Hardening (custom) ----------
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

# ---------- Linker (custom) ----------
LDFLAGS_CUSTOM := \
	-Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack \
	-Wl,--as-needed -Wl,--fatal-warnings \
	-Wl,-z,defs -Wl,-z,text \
	-Wl,--no-undefined \
	-Wl,--build-id=sha1 \
	-pie -flto=auto

ifeq ($(IS_X86_64),x86_64)
LDFLAGS_CUSTOM += -Wl,-z,ibt,-z,shstk
endif

# ---------- Sanitizers ----------
SANITIZE := \
	-fsanitize=address,undefined,float-divide-by-zero \
	-fsanitize=bounds-strict \
	-fsanitize=pointer-compare,pointer-subtract \
	-fsanitize-address-use-after-scope \
	-fno-sanitize-recover=all

ASAN_OPTIONS  := strict_string_checks=1:detect_stack_use_after_return=1:check_initialization_order=1:strict_init_order=1:detect_invalid_pointer_pairs=2
UBSAN_OPTIONS := print_stacktrace=1:halt_on_error=1

# ---------- Optimization ----------
OPT_CUSTOM := -O2 -g -fno-plt -flto=auto

# --- Coverage profile ---
COVERAGE ?= 0

ifeq ($(COVERAGE),1)
  COV_CFLAGS  := --coverage -fprofile-arcs -ftest-coverage
  COV_LDFLAGS := --coverage
else
  COV_CFLAGS  :=
  COV_LDFLAGS :=
endif

# =====================================================================
# CUSTOM profile
# =====================================================================
CFLAGS_custom := \
	$(CSTD) $(DEFINES) \
	$(WARNINGS_COMMON) $(WARNINGS_CUSTOM) \
	$(HARDENING_CUSTOM) \
	$(REPRO) $(OPT_CUSTOM) \
	$(COV_CFLAGS) \
	$(CPPFLAGS) $(CFLAGS)

ifeq ($(STRICT),1)
CFLAGS_custom += -Werror
endif

LDFLAGS_custom := $(LDFLAGS_CUSTOM) $(COV_LDFLAGS) $(LDFLAGS)

# CUSTOM debug
CFLAGS_debug := \
	$(CSTD) $(DEFINES) \
	$(WARNINGS_COMMON) $(WARNINGS_CUSTOM) \
	$(HARDENING_CUSTOM) \
	$(REPRO) -O1 -g3 -DDEBUG \
	$(SANITIZE) $(CPPFLAGS) $(CFLAGS)

LDFLAGS_debug := $(LDFLAGS_CUSTOM) $(SANITIZE) $(LDFLAGS)

# ANALYZE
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
  DEB_CFLAGS   := -O2 -g
  DEB_CPPFLAGS := -D_FORTIFY_SOURCE=2
  DEB_LDFLAGS  := -Wl,-z,relro -Wl,-z,now
endif

WARNINGS_DEBIAN := -Wall -Wextra -Wformat=2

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
SRCS := $(sort $(shell find $(SRC_DIR) -type f -name '*.c' 2>/dev/null))
ifeq ($(strip $(SRCS)),)
$(error No .c files found under $(SRC_DIR)/ — check SRC_DIR)
endif

OBJS_custom  := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/custom/obj/%.o,$(SRCS))
OBJS_debug   := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/debug/obj/%.o,$(SRCS))
OBJS_analyze := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/analyze/obj/%.o,$(SRCS))
OBJS_debian  := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/debian/obj/%.o,$(SRCS))

BIN_custom := $(BUILD_ROOT)/custom/ktul
BIN_debug  := $(BUILD_ROOT)/debug/ktul
BIN_debian := $(BUILD_ROOT)/debian/ktul
TEST_BIN   ?= $(BIN_debug)

COVERAGE_DIR := $(BUILD_ROOT)/coverage

# =====================================================================
# Help
# =====================================================================
.PHONY: help
help:
	@echo "ktul build system"
	@echo ""
	@echo "Build profiles:"
	@echo "  custom          aggressive, arch-specific, full hardening"
	@echo "  debug           custom + ASan/UBSan"
	@echo "  analyze         GCC -fanalyzer"
	@echo "  debian          dpkg-buildflags, reproducible"
	@echo ""
	@echo "Run / install:"
	@echo "  run             run debug binary"
	@echo "  run-custom      run custom binary"
	@echo "  install         install custom binary to PREFIX"
	@echo "  install-debian  install debian binary with DESTDIR"
	@echo ""
	@echo "Quality:"
	@echo "  test            run tests against debug binary"
	@echo "  test-custom     run tests against custom binary"
	@echo "  valgrind        run custom binary under valgrind"
	@echo "  coverage        coverage build + tests + lcov report"
	@echo "  audit           run all security checks"
	@echo "  ci              full pipeline"
	@echo ""
	@echo "Static analysis:"
	@echo "  check           cppcheck + clang-tidy (general)"
	@echo "  check-cert      clang-tidy CERT C checks"
	@echo "  check-misra     cppcheck MISRA addon"
	@echo "  check-security  flawfinder CWE scan"
	@echo "  check-hardening verify binary hardening"
	@echo "  check-sparse    sparse (optional)"
	@echo ""
	@echo "Misc:"
	@echo "  format          clang-format"
	@echo "  doctor          environment check"
	@echo "  sbom            generate SBOM"
	@echo "  repro           reproducibility check"
	@echo "  status          show active flags"
	@echo "  clean           remove build/"
	@echo "  distclean       remove build/ + debian artifacts"
	@echo ""
	@echo "Options:"
	@echo "  STRICT=1        add -Werror to custom"
	@echo "  ARGS='...'      runtime arguments"
	@echo "  PREFIX=/usr     install prefix"

# =====================================================================
# Build profiles
# =====================================================================
.PHONY: custom debug analyze debian

custom:  $(BIN_custom)
debug:   $(BIN_debug)
debian:  $(BIN_debian)

analyze: $(OBJS_analyze)
	@echo "==> analyzer finished (no binary produced)"

# =====================================================================
# Link
# =====================================================================
$(BIN_custom): $(OBJS_custom)
	@mkdir -p $(@D)
	$(CC) $^ $(LDFLAGS_custom) -o $@

$(BIN_debug): $(OBJS_debug)
	@mkdir -p $(@D)
	$(CC) $^ $(LDFLAGS_debug) -o $@

$(BIN_debian): $(OBJS_debian)
	@mkdir -p $(@D)
	$(CC) $^ $(LDFLAGS_debian) -o $@

# =====================================================================
# Compile
# =====================================================================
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

# =====================================================================
# Run
# =====================================================================
.PHONY: run run-custom

run: debug
	@echo "==> $(BIN_debug) $(ARGS)"
	@ASAN_OPTIONS="$(ASAN_OPTIONS)" \
	 UBSAN_OPTIONS="$(UBSAN_OPTIONS)" \
	 ./$(BIN_debug) $(ARGS)

run-custom: custom
	@echo "==> $(BIN_custom) $(ARGS)"
	@./$(BIN_custom) $(ARGS)

# =====================================================================
# Install
# =====================================================================
.PHONY: install install-debian

install: custom
	@if [ "$(DESTDIR)" = "/" ]; then echo "ERROR: DESTDIR must not be /"; exit 1; fi
	install -d "$(DESTDIR)$(BINDIR)"
	install -m 0755 $(BIN_custom) "$(DESTDIR)$(BINDIR)/ktul"
	@if [ -f man/ktul.1 ]; then \
	  install -d "$(DESTDIR)$(MANDIR)"; \
	  install -m 0644 man/ktul.1 "$(DESTDIR)$(MANDIR)/ktul.1"; \
	fi

install-debian: debian
	@if [ "$(DESTDIR)" = "/" ]; then echo "ERROR: DESTDIR must not be /"; exit 1; fi
	install -d "$(DESTDIR)$(BINDIR)"
	install -m 0755 $(BIN_debian) "$(DESTDIR)$(BINDIR)/ktul"
	@if [ -f man/ktul.1 ]; then \
	  install -d "$(DESTDIR)$(MANDIR)"; \
	  install -m 0644 man/ktul.1 "$(DESTDIR)$(MANDIR)/ktul.1"; \
	fi

# =====================================================================
# Clean
# =====================================================================
.PHONY: clean distclean

clean:
	@echo "==> cleaning build/"
	@rm -rf $(BUILD_ROOT)

distclean: clean
	@echo "==> cleaning debian artifacts"
	@rm -f ../ktul_*.deb ../ktul_*.dsc \
	       ../ktul_*.changes ../ktul_*.buildinfo

# =====================================================================
# Format
# =====================================================================
.PHONY: format

format:
	@command -v clang-format >/dev/null || { echo "ERROR: clang-format not found"; exit 1; }
	@echo "==> clang-format"
	@clang-format -i $$(find $(SRC_DIR) -type f \( -name '*.c' -o -name '*.h' \))

# =====================================================================
# Test
# =====================================================================
.PHONY: test test-custom

test: debug
	@echo "==> tests (binary: $(BIN_debug))"
	@if [ ! -d tests/run ]; then echo "  no tests/run dir, skipping"; exit 0; fi
	@for t in tests/run/*.sh; do \
	  [ -x "$$t" ] || continue; \
	  echo "  $$t"; \
	  KTUL_BIN="$(CURDIR)/$(BIN_debug)" \
	  ASAN_OPTIONS="$(ASAN_OPTIONS)" \
	  UBSAN_OPTIONS="$(UBSAN_OPTIONS)" \
	  "$$t" || exit 1; \
	done
	@echo "==> all tests passed"

test-custom: custom
	@echo "==> tests (binary: $(BIN_custom))"
	@if [ ! -d tests/run ]; then echo "  no tests/run dir, skipping"; exit 0; fi
	@for t in tests/run/*.sh; do \
	  [ -x "$$t" ] || continue; \
	  echo "  $$t"; \
	  KTUL_BIN="$(CURDIR)/$(BIN_custom)" \
	  "$$t" || exit 1; \
	done
	@echo "==> all tests passed"

# =====================================================================
# Valgrind
# =====================================================================
.PHONY: valgrind

valgrind:
	@command -v valgrind >/dev/null || { echo "ERROR: valgrind not found (apt: valgrind)"; exit 1; }
	@echo "==> Running full test suite under valgrind"
	@for t in tests/run/*.sh; do \
	    echo "  $$t"; \
	    VALGRIND=1 "$$t" || { echo "FAILED: $$t"; exit 1; }; \
	done
	@echo "==> All tests passed under valgrind — no memory errors detected"

# =====================================================================
# Coverage
# =====================================================================
.PHONY: coverage

COV_CFLAGS   := --coverage -fprofile-arcs -ftest-coverage
COV_LDFLAGS  := --coverage

coverage:
	@command -v lcov >/dev/null || { echo "ERROR: lcov not found"; exit 1; }
	@command -v genhtml >/dev/null || { echo "ERROR: genhtml not found"; exit 1; }
	@$(MAKE) --no-print-directory clean
	@$(MAKE) --no-print-directory COVERAGE=1 custom
	@if [ ! -d tests/run ] || [ -z "$$(ls -A tests/run 2>/dev/null)" ]; then \
	  echo "ERROR: tests/run is empty — create at least one test"; \
	  exit 1; \
	fi
	@for t in tests/run/*.sh; do \
	  echo "  running $$t"; \
	  "$$t" || exit 1; \
	done
	@mkdir -p $(COVERAGE_DIR)
	lcov --capture --directory $(BUILD_ROOT)/custom/obj \
	     --output-file $(COVERAGE_DIR)/coverage.info
	genhtml $(COVERAGE_DIR)/coverage.info --output-directory $(COVERAGE_DIR)/html
	@echo "  report: $(COVERAGE_DIR)/html/index.html"

# =====================================================================
# Static analysis
# =====================================================================
.PHONY: check check-cppcheck check-clang-tidy
.PHONY: check-cert check-misra check-security check-hardening check-sparse

check: check-cppcheck check-clang-tidy

check-cppcheck:
	@command -v cppcheck >/dev/null || { echo "ERROR: cppcheck not found"; exit 1; }
	@echo "==> cppcheck"
	cppcheck --enable=all --inconclusive --std=c11 \
	         --suppress=missingIncludeSystem \
	         --suppress=checkersReport \
	         --error-exitcode=1 \
	         $(SRC_DIR)

check-clang-tidy:
	@command -v clang-tidy >/dev/null || { echo "ERROR: clang-tidy not found"; exit 1; }
	@echo "==> clang-tidy (default checks)"
	@for f in $(SRCS); do \
	  echo "  -> $$f"; \
	  clang-tidy "$$f" -- $(CSTD) $(DEFINES) -Iinclude || exit 1; \
	done

check-cert:
	@command -v clang-tidy >/dev/null || { echo "ERROR: clang-tidy not found"; exit 1; }
	@echo "==> clang-tidy (CERT C)"
	@for f in $(SRCS); do \
	  echo "  -> $$f"; \
	  clang-tidy "$$f" \
	    --checks='-*,cert-*,bugprone-*,clang-analyzer-core.*,clang-analyzer-unix.*,clang-analyzer-deadcode.*,-clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling,-bugprone-easily-swappable-parameters' \
	    --warnings-as-errors='cert-*,clang-analyzer-core.*,clang-analyzer-unix.*' \
	    -- $(CSTD) $(DEFINES) -Iinclude || exit 1; \
	done

check-misra:
	@command -v cppcheck >/dev/null || { echo "ERROR: cppcheck not found"; exit 1; }
	@echo "==> cppcheck (MISRA, full output)"
	cppcheck --addon=misra --enable=all --inconclusive \
         --library=posix --library=gnu --platform=unix64 \
         --std=c11 src/ 2>&1 | grep -c "misra violation"

check-security:
	@command -v flawfinder >/dev/null 2>&1 || { echo "  flawfinder not installed, skipping"; exit 0; }
	@echo "==> flawfinder (CWE scan)"
	@mkdir -p $(BUILD_ROOT)
	-flawfinder --error-level=1 --minlevel=1 --csv $(SRC_DIR) \
	  > $(BUILD_ROOT)/flawfinder.csv
	@echo "  report: $(BUILD_ROOT)/flawfinder.csv"

check-hardening: custom
	@command -v readelf >/dev/null || { echo "ERROR: readelf not found"; exit 1; }
	@echo "==> binary hardening check: $(BIN_custom)"
	@if command -v hardening-check >/dev/null 2>&1; then \
	  hardening-check $(BIN_custom); \
	elif command -v checksec >/dev/null 2>&1; then \
	  checksec --file=$(BIN_custom); \
	else \
	  readelf -lW $(BIN_custom) | grep -q GNU_RELRO \
	    || { echo "  FAIL: RELRO missing"; exit 1; }; \
	  readelf -dW $(BIN_custom) | grep -q BIND_NOW \
	    || { echo "  FAIL: BIND_NOW missing"; exit 1; }; \
	  readelf -hW $(BIN_custom) | grep -q 'Type:.*DYN' \
	    || { echo "  FAIL: not PIE"; exit 1; }; \
	  echo "  OK: RELRO, BIND_NOW, PIE"; \
	fi

check-sparse:
	@command -v sparse >/dev/null 2>&1 || { echo "  sparse not installed, skipping"; exit 0; }
	@echo "==> sparse"
	@sparse $(CSTD) $(DEFINES) $(SRCS)

# =====================================================================
# Audit
# =====================================================================
.PHONY: audit

audit: check-misra check-cert check-security check-hardening
	@echo ""
	@echo "===== AUDIT SUMMARY ====="
	@echo "  MISRA (cppcheck):   see output above"
	@echo "  CERT  (clang-tidy): see output above"
	@echo "  CWE   (flawfinder): $(BUILD_ROOT)/flawfinder.csv"
	@echo "  Hardening:          verified for $(BIN_custom)"
	@echo "========================="

# =====================================================================
# Reproducibility
# =====================================================================
.PHONY: repro repro-reprotest

repro:
	@echo "==> reproducibility check"
	@rm -rf $(BUILD_ROOT)/repro-a $(BUILD_ROOT)/repro-b
	@$(MAKE) --no-print-directory debian BUILD_ROOT=$(BUILD_ROOT)/repro-a
	@$(MAKE) --no-print-directory debian BUILD_ROOT=$(BUILD_ROOT)/repro-b
	@if cmp -s $(BUILD_ROOT)/repro-a/debian/ktul \
	           $(BUILD_ROOT)/repro-b/debian/ktul; then \
	  echo "  OK: identical"; \
	else \
	  echo "  FAIL: binaries differ"; \
	  cmp -l $(BUILD_ROOT)/repro-a/debian/ktul \
	         $(BUILD_ROOT)/repro-b/debian/ktul 2>/dev/null | head || true; \
	  exit 1; \
	fi

repro-reprotest:
	@command -v reprotest >/dev/null || { echo "ERROR: reprotest not found"; exit 1; }
	reprotest '$(MAKE) debian' $(BIN_debian)

# =====================================================================
# CI
# =====================================================================
.PHONY: ci

ci: clean
	@$(MAKE) --no-print-directory custom STRICT=1
	@$(MAKE) --no-print-directory debian
	@$(MAKE) --no-print-directory test
	@$(MAKE) --no-print-directory analyze
	@$(MAKE) --no-print-directory audit
	@$(MAKE) --no-print-directory repro
	@echo "==> CI: all checks passed"

# =====================================================================
# SBOM
# =====================================================================
.PHONY: sbom

sbom:
	@echo "==> SBOM"
	@mkdir -p $(BUILD_ROOT)
	@printf 'name: ktul\nversion: %s\ncommit: %s\nbuild-date: %s\n' \
	  "$(VERSION)" "$(GIT_SHA)" "$$(date -u +%Y-%m-%dT%H:%M:%SZ)" \
	  > $(BUILD_ROOT)/sbom.yaml
	@echo "  $(BUILD_ROOT)/sbom.yaml"

# =====================================================================
# Doctor
# =====================================================================
.PHONY: doctor

doctor:
	@echo "==> toolchain check"
	@command -v $(CC) >/dev/null || { echo "  FAIL: $(CC) not found"; exit 1; }
	@command -v make >/dev/null || { echo "  FAIL: make not found"; exit 1; }
	@command -v cppcheck >/dev/null 2>&1 || echo "  WARN: cppcheck missing"
	@command -v clang-tidy >/dev/null 2>&1 || echo "  WARN: clang-tidy missing"
	@command -v valgrind >/dev/null 2>&1 || echo "  WARN: valgrind missing"
	@command -v checksec >/dev/null 2>&1 || echo "  WARN: checksec missing"
	@command -v hardening-check >/dev/null 2>&1 || echo "  WARN: hardening-check missing"
	@command -v lcov >/dev/null 2>&1 || echo "  WARN: lcov missing"
	@command -v genhtml >/dev/null 2>&1 || echo "  WARN: genhtml missing"
	@command -v flawfinder >/dev/null 2>&1 || echo "  WARN: flawfinder missing"
	@command -v sparse >/dev/null 2>&1 || echo "  WARN: sparse missing"
	@command -v clang-format >/dev/null 2>&1 || echo "  WARN: clang-format missing"
	@command -v reprotest >/dev/null 2>&1 || echo "  WARN: reprotest missing"
	@echo "  CC: $$($(CC) --version | head -1)"
	@echo "  OK: minimum toolchain present"

# =====================================================================
# Status
# =====================================================================
.PHONY: status

status:
	@echo "VERSION           = $(VERSION)"
	@echo "GIT_SHA           = $(GIT_SHA)"
	@echo "SOURCE_DATE_EPOCH = $(SOURCE_DATE_EPOCH)"
	@echo "CC                = $(CC)"
	@echo "Arch              = $(UNAME_M)"
	@echo "x86-64            = $(IS_X86_64)"
	@echo "arm64             = $(IS_ARM64)"
	@echo "dpkg-buildflags   = $(HAVE_DPKG_BUILDFLAGS)"
	@echo "Sources           = $(words $(SRCS)) files"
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