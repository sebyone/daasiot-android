#!/bin/bash
# daas © 2019–2026 Sebyone Srl — MPL-2.0
# File: t06_no_namespace.sh — daasiot-android (tests/auto): the C++ API of android_daas is global, like libdaas: no
#   named namespace in the C/C++ of android_daas/ (include, src, jni) and of android-drivers-sdk/, no "using namespace"
#   in the examples (anonymous namespaces of a .cpp are allowed). Never skips.
# Changes:
#   2026-12-01  Lorenzo Grillo  creation, from t06_no_namespace.sh of daasiot-macos
. "$(dirname "$0")/lib.sh"
cd "$ROOT"
inc=(--include='*.h' --include='*.hpp' --include='*.c' --include='*.cpp' --include='*.cc')
hits="$(grep -rnE "${inc[@]}" '^\s*namespace\s+[A-Za-z_]' android_daas/include android_daas/src android_daas/jni \
    android-drivers-sdk 2>/dev/null)"
[ -z "$hits" ] || fail "named namespace: $hits"
hits="$(grep -rn "${inc[@]}" 'using namespace' examples 2>/dev/null)"
[ -z "$hits" ] || fail "using namespace: $hits"
pass "no namespace"
