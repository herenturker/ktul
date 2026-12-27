#!/bin/bash
set -eu
. "$(dirname "$0")/../lib/common.sh"

if [ "${VALGRIND:-0}" = "1" ]; then
	echo "  SKIP (Landlock LSM incompatible with Valgrind instrumentation)"
	exit 0
fi

REAL_HOME="$HOME"
UNAUTHORIZED_WRITE="/var/tmp/ktul_sandbox_test_$$.txt"
UNAUTHORIZED_READ="/etc/shadow"

setup_env

if [ ! -e /sys/kernel/security/lsm ] || ! grep -q "landlock" /sys/kernel/security/lsm 2>/dev/null; then
	echo "  SKIP (Landlock LSM not enabled on this kernel)"
	exit 0
fi

make_patch "test.patch"

cat > "$MOCK_BIN/checkpatch.pl" <<EOF
#!/bin/bash
if cat "$UNAUTHORIZED_READ" >/dev/null 2>&1; then
    echo "SECURITY_BREACH: read unauthorized file"
    exit 1
fi

if touch "$UNAUTHORIZED_WRITE" 2>/dev/null; then
    rm -f "$UNAUTHORIZED_WRITE"
    echo "SECURITY_BREACH: wrote unauthorized file"
    exit 1
fi

echo "total: 0 errors, 0 warnings, 0 checks, 10 lines checked"
exit 0
EOF
chmod +x "$MOCK_BIN/checkpatch.pl"

make_config

out=$("$KTUL_BIN" -p test.patch 2>&1)
assert_contains "$out" "All patches passed checkpatch" "sandbox blocked unauthorized access and allowed valid run"

if [ -e "$UNAUTHORIZED_WRITE" ]; then
	rm -f "$UNAUTHORIZED_WRITE"
	echo "FAIL: $UNAUTHORIZED_WRITE should not have been created"
	exit 1
fi

echo "  PASS"
