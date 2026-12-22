#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env

cat > "test.patch" <<'EOF'
From abc123def456 Mon Sep 17 00:00:00 2001
Origin: upstream, https://example.com/already-present
Subject: [PATCH] example

---
EOF
make_config

out=$("$KTUL_BIN" -D "https://example.com/commit/" test.patch 2>&1)
assert_contains "$out" "already present" "skip message"
assert_contains "$(cat test.patch)" "Origin: upstream, https://example.com/already-present" "existing origin preserved"

echo "  PASS"
