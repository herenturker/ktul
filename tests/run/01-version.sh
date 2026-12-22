#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env

out=$("$KTUL_BIN" --version 2>&1)
assert_contains "$out" "ktul" "version name"
assert_contains "$out" "MIT License" "license line"
assert_contains "$out" "Repository:" "repo line"
assert_contains "$out" "Built:" "build date line"

echo "  PASS"
