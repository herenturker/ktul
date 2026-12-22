#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env

out=$("$KTUL_BIN" --help 2>&1)
assert_contains "$out" "Usage: ktul [OPTIONS]" "usage line"
assert_contains "$out" "--annotate" "annotate option"
assert_contains "$out" "--dry-run" "dry-run option"
assert_contains "$out" "--checkpatch" "checkpatch option"
assert_contains "$out" "--get-recipients" "recipients option"
assert_contains "$out" "--dep3" "dep3 option"
assert_contains "$out" "--cve-check" "cve option"

echo "  PASS"
