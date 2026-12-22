#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env

# No config initially.
assert_file_exists() { :; }  # no-op override for this test
[ ! -f "$TEST_HOME/.ktulconfig" ] || {
    echo "FAIL: config exists before test" >&2
    exit 1
}

make_patch "test.patch"

# Trigger config creation (default CHECKPATCH_PATH will not exist → checkpatch fails,
# but config must be created first).
set +e
"$KTUL_BIN" -p test.patch >/dev/null 2>&1
set -e

[ -f "$TEST_HOME/.ktulconfig" ] || {
    echo "FAIL: config was not created" >&2
    exit 1
}

assert_contains "$(cat "$TEST_HOME/.ktulconfig")" "PATCH_DIR=./patches" "default patch dir"
assert_contains "$(cat "$TEST_HOME/.ktulconfig")" "CHECKPATCH_PATH=" "checkpatch path"

echo "  PASS"
