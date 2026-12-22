#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"
make_mock "$MOCK_BIN/checkpatch.pl" 1 "TOTAL: 2 errors"
make_config

run_capture "$KTUL_BIN" -p test.patch
assert_exit 1 "$RUN_RC" "checkpatch fail exit"
assert_contains "$RUN_OUT" "checkpatch reported errors" "error message"

echo "  PASS"
