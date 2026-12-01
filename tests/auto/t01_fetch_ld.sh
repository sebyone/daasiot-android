#!/bin/bash
# daas © 2019–2026 Sebyone Srl — MPL-2.0
# File: t01_fetch_ld.sh — daasiot-android (tests/auto): libdaas of the lock installed in android_daas/libdaas/
#   (fetch_ld.sh --check); with the network, the lock matches the catalog (names and published SHA-256, --verify).
#   Skips without a bash 4 (fetch_ld.sh) and when libdaas was never installed (tools/fetch_ld/fetch_ld.sh).
# label: network
# Changes:
#   2026-12-01  Lorenzo Grillo  creation, from t01_fetch_ld.sh of daasiot-macos
. "$(dirname "$0")/lib.sh"
cd "$ROOT"
b="$(bash4)" || skip "fetch_ld.sh needs bash 4 or later"
: > "$LOGS/t01.log"
if [ "${DAAS_TEST_NETWORK:-0}" = 1 ]; then
    "$b" tools/fetch_ld/fetch_ld.sh --verify >> "$LOGS/t01.log" 2>&1 || fail "the lock does not match the catalog (log: $LOGS/t01.log)"
fi
[ -d android_daas/libdaas ] || skip "libdaas not installed (tools/fetch_ld/fetch_ld.sh)"
"$b" tools/fetch_ld/fetch_ld.sh --check >> "$LOGS/t01.log" 2>&1 || fail "libdaas not installed as the lock (log: $LOGS/t01.log)"
pass "fetch_ld"
