#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env

# Patch with no Subject: line
cat > test.patch <<'P'
From abc123 Mon Sep 17 00:00:00 2001
From: Author <a@b>

---
 diff
P
make_config
mkdir -p debian
touch debian/changelog

run_capture "$KTUL_BIN" -C test.patch
assert_exit 1 "$RUN_RC" "no subject error"
assert_contains "$RUN_OUT" "Failed to extract Subject" "error message"

echo "  PASS"
