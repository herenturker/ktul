#!/bin/bash
# tests/lib/common.sh — shared helpers for the ktul test suite.
# Each test sources this file, then calls setup_env().

# Capture repo root before any cd.
REPO_ROOT="${REPO_ROOT:-$(pwd)}"

# Prepare an isolated environment:
#   KTUL_BIN  - path to the binary under test
#   TEST_HOME - fake HOME (holds .ktulconfig)
#   TEST_WORK - fake kernel workdir (cwd for the test)
#   MOCK_BIN  - directory for mock scripts
setup_env() {
    local real_bin="${KTUL_BIN:-$REPO_ROOT/build/custom/ktul}"
    if [ ! -x "$real_bin" ]; then
        echo "ERROR: binary not found: $real_bin" >&2
        echo "  Build it first: make custom STRICT=1" >&2
        exit 1
    fi

    TEST_HOME=$(mktemp -d)
    TEST_WORK=$(mktemp -d)
    MOCK_BIN="$TEST_WORK/mock-scripts"
    mkdir -p "$MOCK_BIN"

    if [ "${VALGRIND:-0}" = "1" ]; then
        local wrapper="$TEST_WORK/ktul-vg"
        cat > "$wrapper" <<EOF
#!/bin/bash
exec valgrind \\
    --leak-check=full \\
    --show-leak-kinds=definite \\
    --errors-for-leak-kinds=definite \\
    --track-origins=yes \\
    --error-exitcode=99 \\
    --quiet \\
    "$real_bin" "\$@"
EOF
        chmod +x "$wrapper"
        KTUL_BIN="$wrapper"
    else
        KTUL_BIN="$real_bin"
    fi

    export HOME="$TEST_HOME"
    export TEST_HOME TEST_WORK MOCK_BIN
    cd "$TEST_WORK" || exit 1
    trap cleanup_env EXIT
}

cleanup_env() {
    cd / 2>/dev/null || true
    [ -n "${TEST_HOME:-}" ] && rm -rf "$TEST_HOME" 2>/dev/null || true
    [ -n "${TEST_WORK:-}" ] && rm -rf "$TEST_WORK" 2>/dev/null || true
}

# Create a mock script that echoes a message and exits with a fixed code.
# Usage: make_mock <path> <exit_code> [<message>]
make_mock() {
    local path="$1" code="$2" msg="${3:-}"
    mkdir -p "$(dirname "$path")"
    cat > "$path" <<EOF
#!/bin/bash
echo "$msg"
exit $code
EOF
    chmod +x "$path"
}

# Create a mock script that logs its arguments to a file, then exits.
# Usage: make_recording_mock <path> <exit_code> <log_file> [<message>]
make_recording_mock() {
    local path="$1" code="$2" log="$3" msg="${4:-}"
    mkdir -p "$(dirname "$path")"
    cat > "$path" <<EOF
#!/bin/bash
printf '%s\n' "\$*" >> "$log"
echo "$msg"
exit $code
EOF
    chmod +x "$path"
}

# Write a .ktulconfig in $TEST_HOME pointing at the mock scripts.
# Usage: make_config [<checkpatch_path> <maintainer_path>]
make_config() {
    local checkpatch="${1:-$MOCK_BIN/checkpatch.pl}"
    local maintainer="${2:-$MOCK_BIN/get_maintainer.pl}"
    cat > "$TEST_HOME/.ktulconfig" <<EOF
PATCH_DIR=./patches
CHECKPATCH_PATH=$checkpatch
MAINTAINER_PATH=$maintainer
DEFAULT_TEXT_EDITOR=nano
DEFAULT_VIRTUAL_TESTER=qemu-system-x86_64
EOF
}

# Write a minimal patch file with a Subject: header.
# Usage: make_patch <path> [<subject>]
make_patch() {
    local path="$1" subject="${2:-[PATCH] example change}"
    cat > "$path" <<EOF
From abc123def456 Mon Sep 17 00:00:00 2001
From: Test Author <test@example.com>
Subject: $subject

Description text.

---
 diff --git a/foo b/foo
EOF
}

# --- Assertions ----------------------------------------------------------

assert_contains() {
    local haystack="$1" needle="$2" label="${3:-assert}"
    if ! grep -qF -- "$needle" <<< "$haystack"; then
        echo "FAIL [$label]: output does not contain '$needle'" >&2
        echo "--- output ---" >&2
        echo "$haystack" >&2
        echo "--------------" >&2
        exit 1
    fi
}

assert_not_contains() {
    local haystack="$1" needle="$2" label="${3:-assert}"
    if grep -qF -- "$needle" <<< "$haystack"; then
        echo "FAIL [$label]: output unexpectedly contains '$needle'" >&2
        exit 1
    fi
}

assert_file_exists() {
    local path="$1" label="${2:-assert}"
    if [ ! -f "$path" ]; then
        echo "FAIL [$label]: file does not exist: $path" >&2
        exit 1
    fi
}

assert_exit() {
    local expected="$1" actual="$2" label="${3:-assert}"
    if [ "$actual" != "$expected" ]; then
        echo "FAIL [$label]: expected exit $expected, got $actual" >&2
        exit 1
    fi
}

# Run a command, capturing output and exit code without tripping `set -e`.
# Sets: $RUN_OUT  $RUN_RC
run_capture() {
    set +e
    RUN_OUT=$("$@" 2>&1)
    RUN_RC=$?
    set -e
}