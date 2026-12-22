#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "p1.patch" "[PATCH 1/2] first"
make_patch "p2.patch" "[PATCH 2/2] second"

cat > "$MOCK_BIN/get_maintainer.pl" <<'EOF'
#!/bin/bash
echo "John Doe <john@example.com> (maintainer)"
echo "Jane Smith <jane@example.com> (reviewer)"
EOF
chmod +x "$MOCK_BIN/get_maintainer.pl"
make_config

out=$("$KTUL_BIN" -r p1.patch p2.patch 2>&1)

count=$(echo "$out" | grep -cF "john@example.com" || true)
if [ "$count" != "1" ]; then
    echo "FAIL: expected 1 dedup'd john@example.com, got $count" >&2
    exit 1
fi
assert_contains "$out" "p1.patch" "first patch in command"
assert_contains "$out" "p2.patch" "second patch in command"

echo "  PASS"
