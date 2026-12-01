#!/bin/bash
# daas © 2019–2026 Sebyone Srl — MPL-2.0
# File: t05_packages.sh — daasiot-android (tests/auto): draft packages (build_dist.py build --draft, with the AAR of
#   t03) have the layout of platforms/dist.json, MANIFEST.json, SHA256SUMS and <package>.tar.gz.sha256; the aar package
#   carries the AAR and the example, the drivers-sdk the compiled BLE driver and blew (libblew.a, blew.jar) of every
#   ABI of the lock; no package holds a driver source (driver_sources of dist.json) or a .java of blew, aar and
#   drivers-sdk no source of android_daas; the source package leaves out the files for developers. Skips without the
#   AAR of t03.
# Changes:
#   2026-12-01  Lorenzo Grillo  creation, from t05_packages.sh of daasiot-macos
. "$(dirname "$0")/lib.sh"
cd "$ROOT"
v="$(version)"
aar="$ROOT/out/tests/aar/android_daas-$v-release.aar"
[ -f "$aar" ] || skip "run t03 first ($aar)"
out="$ROOT/out/tests/dist"
rm -rf "$out"
"$PY" platforms/scripts/build_dist.py build --draft --out "$out" --aar "$aar" > "$LOGS/t05.log" 2>&1 ||
    fail "build_dist (log: $LOGS/t05.log)"
st="$out/stages/draft"
for p in aar drivers-sdk-static src; do
    n="daasiot-android-$v-$p"
    [ -f "$st/$n/MANIFEST.json" ] && [ -f "$st/$n/SHA256SUMS" ] || fail "$p: MANIFEST.json or SHA256SUMS missing"
    sha256_check "$st/$n" SHA256SUMS || fail "$p: SHA256SUMS does not match"
    [ -f "$st/$n.tar.gz" ] && sha256_check "$st" "$n.tar.gz.sha256" || fail "$p: $n.tar.gz.sha256 missing or wrong"
done
a="$st/daasiot-android-$v-aar"
[ -f "$a/android_daas-$v-release.aar" ] || fail "aar: no android_daas-$v-release.aar"
[ -f "$a/examples/simple_node/build.gradle.kts" ] || fail "aar: no examples/simple_node"
d="$st/daasiot-android-$v-drivers-sdk-static"
for abi in $(lock_abis); do
    for f in libdaas_drv_ble.a libblew.a blew.jar DRIVERS.txt; do
        [ -f "$d/android_daas/drivers_kit/android-$abi/static/$f" ] || fail "drivers-sdk: no $abi $f"
    done
done
[ -d "$d/android-drivers-sdk/template" ] || fail "drivers-sdk: no template"
s="$st/daasiot-android-$v-src"
for x in CLAUDE.md daas-build.yaml tests platforms docs/developers android_daas/libdaas android_daas/drivers_kit; do
    [ -e "$s/$x" ] && fail "src: $x in the source package"
done
find "$s" -name '*.py' | grep -q . && fail "src: Python in the source package"
# the specialized drivers go out compiled only, blew as classes (the AAR, blew.jar)
hits="$(find "$st" -path '*android-drivers-sdk/ble*' -o -name build_drivers_kit.py | head -3)"
[ -z "$hits" ] || fail "driver sources in a package: $hits"
hits="$(find "$st" -path '*it/sebyone/blew/*.java' | head -3)"
[ -z "$hits" ] || fail "Java sources of blew in a package: $hits"
# the packages other than src carry compiled code only
hits="$(find "$st"/daasiot-android-$v-aar "$st"/daasiot-android-$v-drivers-sdk-static \
    -path '*/android_daas/src/*' -o -path '*/android_daas/jni/*' -o -path '*/android_daas/java/*' | head -3)"
[ -z "$hits" ] || fail "sources of android_daas in a binary package: $hits"
pass "packages"
