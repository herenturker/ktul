#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"
make_config

# Changelog WITHOUT "UNRELEASED" → triggers version bump
mkdir -p debian
cat > debian/changelog <<'E'
linux (6.12.121-1) trixie; urgency=medium

  * Initial release

 -- Test Author <test@example.com>  Mon, 01 Jan 2024 00:00:00 +0000
E

out=$("$KTUL_BIN" -C test.patch 2>&1)

content=$(cat debian/changelog)
assert_contains "$content" "6.12.121-2" "revision bumped 1 → 2"
assert_contains "$content" "UNRELEASED" "new unreleased block"
assert_contains "$content" "example change" "subject in entry"

echo "  PASS"
