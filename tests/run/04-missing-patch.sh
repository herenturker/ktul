#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_config

run_capture "$KTUL_BIN" --no-such-option
assert_exit 1 "$RUN_RC" "invalid option exit"
assert_contains "$RUN_OUT" "Invalid option" "error message"

echo "  PASS"
