#!/bin/bash
# daas © 2019–2026 Sebyone Srl — MPL-2.0
#
# File: make_release.sh — daasiot-android (platforms)
#
# Release procedure of daasiot-android (docs/developers/repo-target-and-tarballs-conventions.md, §7;
# docs/developers/publishing.md) on a developer machine with the NDK, a JDK and android.jar: libdaas of the lock (verify
# against the catalog, check), the drivers_kit (check), the AAR without Gradle (build_aar.py), the black-box tests, the
# packages (build_dist.py manifest, build, verify). Publication is done by the DaaS Build Console (daas-build.yaml,
# platforms/daas_builder.sh): this script never publishes.
#
#   platforms/make_release.sh [--draft] [--skip-tests]
#
# Contributors:
#   Lorenzo Grillo
#
# This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
# If a copy of the MPL was not distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
#
# Changes:
#   2026-12-01  Lorenzo Grillo  creation, from make_release.sh of daasiot-macos (the AAR of build_aar.py)
set -euo pipefail
cd "$(dirname "$0")/.."
PY="${PYTHON:-python3}"
DRAFT=""; TESTS=1
for a in "$@"; do
    case "$a" in
        --draft) DRAFT="--draft" ;;
        --skip-tests) TESTS=0 ;;
        *) echo "usage: $0 [--draft] [--skip-tests]"; exit 2 ;;
    esac
done
v="$(tr -d '[:space:]' < VERSION)"

echo "== 1. version $v"
echo "== 2. libdaas and the drivers_kit"
bash tools/fetch_ld/fetch_ld.sh --verify
bash tools/fetch_ld/fetch_ld.sh --check
"$PY" android-drivers-sdk/build_drivers_kit.py --check
echo "== 3. AAR"
"$PY" platforms/scripts/build_aar.py --out out/aar
if [ "$TESTS" = 1 ]; then
    echo "== 4. tests"
    tests/run_tests.sh
fi
echo "== 5. packages"
"$PY" platforms/scripts/build_dist.py manifest
"$PY" platforms/scripts/build_dist.py build $DRAFT --aar "out/aar/android_daas-$v-release.aar"
[ -n "$DRAFT" ] || "$PY" platforms/scripts/build_dist.py verify
echo "== 6. manual cases: tests/manual/ (reports in tests/manual/reports/)"
echo "== 7. publication: DaaS Build Console (daas-build.yaml)"
echo "== 8. git: commit and tag v$v with the OK of the owner"
