#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"

LOG="$TEST_WORK/checkpatch.log"
make_recording_mock "$MOCK_BIN/checkpatch.pl" 0 "$LOG" "TOTAL: 0 errors"
make_config

out=$("$KTUL_BIN" -p test.patch 2>&1)
assert_contains "$out" "All patches passed checkpatch" "success"
[ -f "$LOG" ] || { echo "FAIL: checkpatch was not invoked" >&2; exit 1; }
assert_contains "$(cat "$LOG")" "--strict" "strict flag passed"
assert_contains "$(cat "$LOG")" "--codespell" "codespell flag passed"
assert_contains "$(cat "$LOG")" "test.patch" "patch path passed"

echo "  PASS"
