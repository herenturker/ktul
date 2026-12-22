#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env

# Patch without "From <hash>" line
cat > test.patch <<'P'
From: Author <a@b>
Subject: [PATCH] no hash here

---
 diff
P
make_config

run_capture "$KTUL_BIN" -D "" test.patch
assert_exit 1 "$RUN_RC" "no hash + no origin error"
assert_contains "$RUN_OUT" "Failed to extract patch hash" "error message"

echo "  PASS"
