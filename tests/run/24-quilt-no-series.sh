#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"
make_config

# No debian/ directory at all
run_capture "$KTUL_BIN" -q test.patch
assert_exit 1 "$RUN_RC" "missing series error"
assert_contains "$RUN_OUT" "Cannot access debian/patches/series" "error message"

echo "  PASS"
