#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"
setup_env

# From: header with MIME-encoded author name
cat > test.patch <<'P'
From abc123def456 Mon Sep 17 00:00:00 2001
From: =?UTF-8?Q?Test_Author?= <test@example.com>
Subject: [PATCH] example change

---
 diff
P
make_config

out=$("$KTUL_BIN" -D "https://example.com/" test.patch 2>&1)

content=$(cat test.patch)
assert_contains "$content" "Author: Test Author" "MIME _ decoded to space"

echo "  PASS"
