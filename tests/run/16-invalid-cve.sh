#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"
make_config

run_capture "$KTUL_BIN" -S "not-a-cve" test.patch
assert_exit 1 "$RUN_RC" "invalid cve exit"
assert_contains "$RUN_OUT" "Invalid CVE ID format" "error message"

echo "  PASS"
