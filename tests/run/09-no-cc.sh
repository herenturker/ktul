#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"

cat > "$MOCK_BIN/get_maintainer.pl" <<'EOF'
#!/bin/bash
echo "John Doe <john@example.com> (maintainer:LINUX KERNEL)"
echo "Jane Smith <jane@example.com> (reviewer)"
EOF
chmod +x "$MOCK_BIN/get_maintainer.pl"
make_config

out=$("$KTUL_BIN" -r -n test.patch 2>&1)
assert_contains "$out" "john@example.com" "maintainer included"
assert_not_contains "$out" "jane@example.com" "reviewer excluded"

echo "  PASS"
