#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"
make_config

# Feed interactive answers via stdin:
# Q1: "n" (custom config path)
# Q2: filepath
# Q3: invalid memory size → should error out
set +e
out=$(printf 'n\ntest.patch\nnotamemsize\n' | "$KTUL_BIN" -t 2>&1)
rc=$?
set -e

assert_exit 1 "$rc" "invalid memory rejected"
assert_contains "$out" "Memory size must end with 'M' or 'G'" "validation message"

echo "  PASS"
