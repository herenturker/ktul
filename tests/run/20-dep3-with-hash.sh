#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"
make_config

# Trailing-slash URL → should concatenate with extracted hash
out=$("$KTUL_BIN" -D "https://example.com/" test.patch 2>&1)

content=$(cat test.patch)
assert_contains "$content" "Origin: upstream, https://example.com/abc123def456" "URL + hash concatenated"
assert_contains "$content" "Author: Test Author" "author extracted"

echo "  PASS"
