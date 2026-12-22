#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_mock "$MOCK_BIN/checkpatch.pl" 0 "PASS"
make_config

run_capture "$KTUL_BIN" -p nonexistent.patch
assert_exit 1 "$RUN_RC" "missing patch file exit"
assert_contains "$RUN_OUT" "Failed to open patch file" "error message"

echo "  PASS"
