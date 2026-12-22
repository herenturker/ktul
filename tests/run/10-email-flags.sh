#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env
make_patch "test.patch"

cat > "$MOCK_BIN/get_maintainer.pl" <<'EOF'
#!/bin/bash
echo "John Doe <john@example.com> (maintainer)"
EOF
chmod +x "$MOCK_BIN/get_maintainer.pl"
make_config

out=$("$KTUL_BIN" -r -a -d -c test.patch 2>&1)
assert_contains "$out" "--annotate" "annotate flag"
assert_contains "$out" "--dry-run" "dry-run flag"
assert_contains "$out" "--confirm=always" "confirm flag"

echo "  PASS"
