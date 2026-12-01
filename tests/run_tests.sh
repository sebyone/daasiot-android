#!/bin/bash
# daas © 2019–2026 Sebyone Srl — MPL-2.0
#
# File: run_tests.sh — daasiot-android (tests)
#
# Runs the black-box tests of tests/auto/ (t<NN>_<name>.sh, exit 0 / 1 / 77 = pass / fail / skip), each in its own
# process; logs in out/tests/.
#
#   tests/run_tests.sh [--network] [--only t03]
#
# Contributors:
#   Lorenzo Grillo
#
# This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
# If a copy of the MPL was not distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
#
# Changes:
#   2026-12-01  Lorenzo Grillo  creation, from run_tests.sh of daasiot-macos
cd "$(dirname "$0")/.."
ONLY=""
while [ $# -gt 0 ]; do
    case "$1" in
        --network) export DAAS_TEST_NETWORK=1 ;;
        --only) shift; ONLY="$1" ;;
        *) echo "usage: $0 [--network] [--only tNN]"; exit 2 ;;
    esac
    shift
done
p=0; f=0; s=0
for t in tests/auto/t[0-9][0-9]_*.sh; do
    [ -n "$ONLY" ] && [[ "$(basename "$t")" != "$ONLY"* ]] && continue
    printf "%-28s " "$(basename "$t" .sh)"
    out="$(bash "$t" 2>&1)"; rc=$?
    case $rc in
        0) p=$((p+1)); echo "pass" ;;
        77) s=$((s+1)); echo "skip  ${out##*SKIP: }" ;;
        *) f=$((f+1)); echo "FAIL"; echo "$out" | tail -5 | sed 's/^/    /' ;;
    esac
done
echo "pass $p, fail $f, skip $s"
[ $f -eq 0 ]
