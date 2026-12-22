#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_config

# Series exists but source patch does NOT
mkdir -p debian/patches/bugfix/all
touch debian/patches/series

run_capture "$KTUL_BIN" -q nonexistent.patch
assert_exit 1 "$RUN_RC" "missing source error"
assert_contains "$RUN_OUT" "Failed to open source patch file" "error message"

echo "  PASS"
