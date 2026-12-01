#!/bin/bash
# daas © 2019–2026 Sebyone Srl — MPL-2.0
# File: t02_drivers_kit.sh — daasiot-android (tests/auto): the drivers lock is for the libdaas of the lock and has an
#   entry of the libdaas lock for each of its kits, blew has its SHA-256 in the lock; the drivers_kit of every entry is
#   installed (android-drivers-sdk/build_drivers_kit.py --check). Skips the kit when android_daas/drivers_kit/ was never
#   built (it needs the NDK and the DaaS Build Console).
# Changes:
#   2026-12-01  Lorenzo Grillo  creation, from t02_drivers_kit.sh of daasiot-macos
. "$(dirname "$0")/lib.sh"
cd "$ROOT"
msg="$("$PY" - <<'PY'
import json
dlock = json.load(open("android-drivers-sdk/libdaas-drivers.lock.json"))
llock = json.load(open("android_daas/libdaas.lock.json"))
if dlock["libdaas"] != llock["version"]:
    print("the drivers lock is for libdaas %s, the libdaas lock is %s" % (dlock["libdaas"], llock["version"]))
for k in dlock["kits"]:
    if k not in llock["packages"]:
        print("%s of the drivers lock is not in the libdaas lock" % k)
for k, p in dlock["blew"]["packages"].items():
    if not p.get("sha256"):
        print("blew %s without SHA-256" % k)
PY
)" || fail "the locks cannot be read"
[ -z "$msg" ] || fail "$msg"
[ -d android_daas/drivers_kit ] || skip "drivers_kit not built (android-drivers-sdk/build_drivers_kit.py)"
"$PY" android-drivers-sdk/build_drivers_kit.py --check > "$LOGS/t02.log" 2>&1 || fail "drivers_kit missing (log: $LOGS/t02.log)"
pass "drivers_kit"
