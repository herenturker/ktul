#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"

mkdir -p debian
cat > debian/changelog <<'EOF'
linux (6.12.121-1) trixie; urgency=medium

  * Initial release

 -- Test Author <test@example.com>  Mon, 01 Jan 2024 00:00:00 +0000
EOF
make_config

out=$("$KTUL_BIN" -C -b "123456" test.patch 2>&1)

content=$(cat debian/changelog)
assert_contains "$content" "UNRELEASED" "new UNRELEASED block"
assert_contains "$content" "example change" "subject included"
assert_contains "$content" "Closes: #123456" "bug reference"

echo "  PASS"
