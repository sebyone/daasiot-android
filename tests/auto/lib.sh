#!/bin/bash
# daas © 2019–2026 Sebyone Srl — MPL-2.0
#
# File: lib.sh — daasiot-android (tests/auto)
#
# Helpers of the black-box tests: repository root, Python, logs, pass/fail/skip (exit 0 / 1 / 77), the tools of the
# Android build found as build_aar.py finds them (NDK, android.jar, JDK) and a bash 4 for tools/fetch_ld/fetch_ld.sh.
# A test that needs a tool which is missing skips.
#
# Contributors:
#   Lorenzo Grillo
#
# This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
# If a copy of the MPL was not distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
#
# Changes:
#   2026-12-01  Lorenzo Grillo  creation, from lib.sh of daasiot-macos (NDK, android.jar, JDK instead of cmake builds)
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
PY="${PYTHON:-python3}"
LOGS="${DAAS_TEST_LOGS:-$ROOT/out/tests}"
mkdir -p "$LOGS"
pass() { echo "PASS: $*"; exit 0; }
fail() { echo "FAIL: $*"; exit 1; }
skip() { echo "SKIP: $*"; exit 77; }
version() { tr -d '[:space:]' < "$ROOT/VERSION"; }
# the ABIs of android_daas/libdaas.lock.json, one per line (android-<abi>/static -> <abi>)
lock_abis() {
    "$PY" -c 'import json, sys
for k in json.load(open(sys.argv[1]))["packages"]: print(k.split("/")[0][len("android-"):])' \
        "$ROOT/android_daas/libdaas.lock.json"
}
# the Android SDK folders where an NDK or android.jar may be
sdk_dirs() {
    for d in "${ANDROID_HOME:-}" "${ANDROID_SDK_ROOT:-}" "$HOME/Library/Android/sdk" "$HOME/Android/Sdk"; do
        [ -n "$d" ] && [ -d "$d" ] && echo "$d"
    done
}
# find_ndk: ANDROID_NDK_HOME, ANDROID_NDK_ROOT, the newest <sdk>/ndk/<version>
find_ndk() {
    local n d
    for n in "${ANDROID_NDK_HOME:-}" "${ANDROID_NDK_ROOT:-}"; do
        [ -n "$n" ] && [ -f "$n/build/cmake/android.toolchain.cmake" ] && { echo "$n"; return 0; }
    done
    for d in $(sdk_dirs); do
        n="$(ls -d "$d"/ndk/*/ 2>/dev/null | sort -V | tail -1)"
        [ -n "$n" ] && [ -f "$n/build/cmake/android.toolchain.cmake" ] && { echo "${n%/}"; return 0; }
    done
    return 1
}
# find_android_jar: ANDROID_JAR, the android-jar tool of the builder, the newest <sdk>/platforms/android-*/android.jar
find_android_jar() {
    local j d
    [ -n "${ANDROID_JAR:-}" ] && [ -f "$ANDROID_JAR" ] && { echo "$ANDROID_JAR"; return 0; }
    if command -v android-jar > /dev/null; then
        j="$(android-jar 2>/dev/null)"; [ -n "$j" ] && [ -f "$j" ] && { echo "$j"; return 0; }
    fi
    for d in $(sdk_dirs); do
        j="$(ls "$d"/platforms/android-*/android.jar 2>/dev/null | sort -V | tail -1)"
        [ -n "$j" ] && { echo "$j"; return 0; }
    done
    return 1
}
# has_jdk: javac and jar that run (the /usr/bin stubs of macOS fail without a JDK)
has_jdk() { javac -version > /dev/null 2>&1 && jar --version > /dev/null 2>&1; }
# bash4: a bash 4 or later for fetch_ld.sh (mapfile, associative arrays); macOS /bin/bash is 3.2
bash4() {
    local b
    for b in bash /opt/homebrew/bin/bash /usr/local/bin/bash; do
        command -v "$b" > /dev/null && "$b" -c '[ "${BASH_VERSINFO[0]}" -ge 4 ]' 2>/dev/null && { command -v "$b"; return 0; }
    done
    return 1
}
# sha256_check <dir> <file>: checks a sha256sum-style list inside <dir>
sha256_check() {
    if command -v sha256sum > /dev/null; then (cd "$1" && sha256sum -c "$2" > /dev/null)
    else (cd "$1" && shasum -a 256 -c "$2" > /dev/null); fi
}
