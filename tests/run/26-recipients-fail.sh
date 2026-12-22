#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"

# get_maintainer returns non-zero → ktul must abort
make_mock "$MOCK_BIN/get_maintainer.pl" 1 "fatal: not a git repository"
make_config

run_capture "$KTUL_BIN" -r test.patch
assert_exit 1 "$RUN_RC" "recipients failure aborts"
assert_contains "$RUN_OUT" "Failed to fetch recipients" "error message"

echo "  PASS"
