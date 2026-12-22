#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"
make_mock "$MOCK_BIN/checkpatch.pl" 0 "PASS"

cat > "$MOCK_BIN/get_maintainer.pl" <<'EOF'
#!/bin/bash
echo "John Doe <john@example.com> (maintainer)"
EOF
chmod +x "$MOCK_BIN/get_maintainer.pl"
make_config

out=$("$KTUL_BIN" test.patch 2>&1)
assert_contains "$out" "No flags specified" "default warning"
assert_contains "$out" "All patches passed checkpatch" "checkpatch ran"
assert_contains "$out" "git send-email" "email command generated"

echo "  PASS"
