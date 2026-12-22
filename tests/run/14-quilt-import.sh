#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"

mkdir -p debian/patches/bugfix/all
touch debian/patches/series
make_config

out=$("$KTUL_BIN" -q test.patch 2>&1)

[ -f "debian/patches/bugfix/all/test.patch" ] || {
    echo "FAIL: patch not copied to bugfix/all/" >&2
    exit 1
}
assert_contains "$(cat debian/patches/series)" "bugfix/all/test.patch" "series entry"

echo "  PASS"
