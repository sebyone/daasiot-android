#!/bin/bash
# daas © 2019–2026 Sebyone Srl — MPL-2.0
# File: t03_aar.sh — daasiot-android (tests/auto): the AAR built without Gradle (platforms/scripts/build_aar.py, into
#   out/tests/aar/) has AndroidManifest.xml (package it.sebyone.daas, minSdkVersion), proguard.txt, R.txt, classes.jar
#   with DaasNode and the Java side of blew compiled (no .java), and jni/<abi>/libandroid_daas_jni.so for exactly the
#   ABIs of the lock, each exporting JNI_OnLoad, the JNI functions of DaasNode and those of blew (linked whole).
#   Skips without the NDK, android.jar, a JDK or cmake, and when libdaas or the drivers_kit is not installed.
# Changes:
#   2026-12-01  Lorenzo Grillo  creation (t03_build.sh of daasiot-macos, for the AAR)
. "$(dirname "$0")/lib.sh"
cd "$ROOT"
ndk="$(find_ndk)" || skip "Android NDK not found (ANDROID_NDK_HOME)"
ajar="$(find_android_jar)" || skip "android.jar not found (ANDROID_JAR, ANDROID_HOME)"
has_jdk || skip "JDK not found (javac, jar)"
command -v cmake > /dev/null || skip "cmake not found"
[ -d android_daas/libdaas ] || skip "libdaas not installed (tools/fetch_ld/fetch_ld.sh)"
[ -d android_daas/drivers_kit ] || skip "drivers_kit not built (android-drivers-sdk/build_drivers_kit.py)"
out="$ROOT/out/tests/aar"
rm -rf "$out"
"$PY" platforms/scripts/build_aar.py --out "$out" --ndk "$ndk" --android-jar "$ajar" > "$LOGS/t03.log" 2>&1 ||
    fail "build_aar.py (log: $LOGS/t03.log)"
aar="$out/android_daas-$(version)-release.aar"
[ -f "$aar" ] || fail "no $aar"
nm="$(ls "$ndk"/toolchains/llvm/prebuilt/*/bin/llvm-nm 2>/dev/null | head -1)"
msg="$("$PY" - "$aar" "$out/check" "$nm" $(lock_abis) <<'PY'
import io, os, re, subprocess, sys, zipfile
aar, work, nm, abis = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4:]
z = zipfile.ZipFile(aar)
names = set(z.namelist())
for f in ("AndroidManifest.xml", "classes.jar", "proguard.txt", "R.txt"):
    if f not in names:
        print("no %s in the AAR" % f)
man = z.read("AndroidManifest.xml").decode("utf-8") if "AndroidManifest.xml" in names else ""
if 'package="it.sebyone.daas"' not in man or "minSdkVersion" not in man:
    print("AndroidManifest.xml without package it.sebyone.daas or minSdkVersion")
if "classes.jar" in names:
    jar = set(zipfile.ZipFile(io.BytesIO(z.read("classes.jar"))).namelist())
    for c in ("it/sebyone/daas/DaasNode.class", "it/sebyone/blew/Blew.class"):
        if c not in jar:
            print("no %s in classes.jar" % c)
    if any(n.endswith(".java") for n in jar):
        print("Java sources in classes.jar")
libs = {n.split("/")[1] for n in names if re.fullmatch(r"jni/[^/]+/libandroid_daas_jni\.so", n)}
if libs != set(abis):
    print("jni/ has %s, the lock %s" % (sorted(libs), sorted(abis)))
if nm:
    for abi in sorted(libs):
        so = z.extract("jni/%s/libandroid_daas_jni.so" % abi, work)
        syms = subprocess.run([nm, "-D", "--defined-only", so], stdout=subprocess.PIPE, universal_newlines=True).stdout
        for need in ("JNI_OnLoad", "Java_it_sebyone_daas_DaasNode_", "Java_it_sebyone_blew_"):
            if need not in syms:
                print("%s: %s not exported" % (abi, need))
PY
)" || fail "the AAR cannot be read"
[ -z "$msg" ] || fail "$msg"
pass "AAR of $(lock_abis | paste -sd' ' -)"
