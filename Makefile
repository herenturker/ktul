CC         ?= gcc
CSTD       := -std=c11 -D_GNU_SOURCE
SRC_DIR    := src
BUILD_ROOT := build
ARGS       ?=

PREFIX     ?= /usr/local
BINDIR     ?= $(PREFIX)/bin
MANDIR     ?= $(PREFIX)/share/man/man1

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

# ---------- Portable Hardening ----------
HARDENING := \
	-D_FORTIFY_SOURCE=3 \
	-fstack-protector-strong \
	-fstack-clash-protection \
	-fno-common \
	-fno-omit-frame-pointer \
	-fPIE \
	-ftrivial-auto-var-init=zero \
	-fstrict-flex-arrays=3 \
	-fzero-call-used-regs=used-gpr \
	-Wformat-nonliteral \

OPTIMIZE ?= -O2 -g -fno-plt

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
CFLAGS_release := $(CSTD) $(WARNINGS) $(HARDENING) $(OPTIMIZE) -DNDEBUG $(CPPFLAGS) $(CFLAGS)
CFLAGS_debug   := $(CSTD) $(WARNINGS) $(HARDENING) -O1 -g3 -DDEBUG $(SANITIZE) $(CPPFLAGS) $(CFLAGS)
CFLAGS_analyze := $(CSTD) $(WARNINGS) -O0 -g3 -fanalyzer $(CPPFLAGS) $(CFLAGS)

LDFLAGS_release := $(BASE_LDFLAGS) $(LDFLAGS)
LDFLAGS_debug   := $(BASE_LDFLAGS) $(SANITIZE) $(LDFLAGS)
LDFLAGS_analyze := $(BASE_LDFLAGS) $(LDFLAGS)

# ---------- Sources & per-config objects ----------
SRCS := $(sort $(shell find $(SRC_DIR) -type f -name '*.c'))

OBJS_release := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/release/obj/%.o,$(SRCS))
OBJS_debug   := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/debug/obj/%.o,$(SRCS))
OBJS_analyze := $(patsubst $(SRC_DIR)/%.c,$(BUILD_ROOT)/analyze/obj/%.o,$(SRCS))

BIN_release := $(BUILD_ROOT)/release/ktul
BIN_debug   := $(BUILD_ROOT)/debug/ktul

# ---------- Targets ----------
.PHONY: all compile run run-release auto release debug analyze install uninstall clean format deb-release

all: release

compile: release

run: debug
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

install: $(BIN_release)
	install -d $(DESTDIR)$(BINDIR)
	install -m 0755 $(BIN_release) $(DESTDIR)$(BINDIR)/ktul
	@if [ -f man/ktul.1 ]; then \
		install -d $(DESTDIR)$(MANDIR); \
		install -m 0644 man/ktul.1 $(DESTDIR)$(MANDIR)/ktul.1; \
	fi

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/ktul
	rm -f $(DESTDIR)$(MANDIR)/ktul.1

clean:
	@echo "Cleaning up..."
	@rm -rf $(BUILD_ROOT)

format:
	@echo "Formatting source files..."
	@clang-format -i $$(find $(SRC_DIR) -type f \( -name '*.c' -o -name '*.h' \))

deb-release:
ifndef VER
	$(error Usage: make deb-release VER=0.3.1)
endif
	@echo "==> Packaging ktul $(VER) for Debian..."
	git checkout debian/latest
	git merge main --no-edit
	dch -v $(VER)-1 "New upstream release ($(VER))."
	git commit -am "debian: release $(VER)-1"
	git archive --format=tar.gz --prefix=ktul-$(VER)/ main > ../ktul_$(VER).orig.tar.gz
	dpkg-buildpackage -us -uc
	sudo apt install -y ../ktul_$(VER)-1_amd64.deb
	fakeroot debian/rules clean
	rm -f ../ktul_$(VER)*
	git checkout main
	@echo "==> Successfully built, installed, and cleaned up ktul $(VER)-1!"
