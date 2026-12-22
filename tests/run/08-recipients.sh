#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"

cat > "$MOCK_BIN/get_maintainer.pl" <<'EOF'
#!/bin/bash
echo "John Doe <john@example.com> (maintainer:LINUX KERNEL)"
echo "Jane Smith <jane@example.com> (reviewer)"
echo "linux-kernel@vger.kernel.org (open list)"
EOF
chmod +x "$MOCK_BIN/get_maintainer.pl"

make_config

out=$("$KTUL_BIN" -r test.patch 2>&1)
assert_contains "$out" "git send-email" "command generated"
assert_contains "$out" "john@example.com" "maintainer in --to"
assert_contains "$out" "jane@example.com" "reviewer in --cc"
assert_contains "$out" "linux-kernel@vger.kernel.org" "list in --cc"

echo "  PASS"
