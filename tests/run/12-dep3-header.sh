#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"
make_config

out=$("$KTUL_BIN" -D "https://example.com/commit/" -b "123456" test.patch 2>&1)

content=$(cat test.patch)
assert_contains "$content" "Origin: upstream, https://example.com/commit/abc123def456" "origin line"
assert_contains "$content" "Bug-Debian: https://bugs.debian.org/123456" "bug line"
assert_contains "$content" "Forwarded: not-needed" "forwarded line"
assert_contains "$content" "Last-Update: " "last-update line"

echo "  PASS"
