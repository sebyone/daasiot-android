<!-- daas © 2019–2026 Sebyone Srl -->
<!-- Contributors: Lorenzo Grillo -->

# Developing daasiot-android

For who develops this repository, as §5 of [repo-target-and-tarballs-conventions.md](repo-target-and-tarballs-conventions.md).

## After cloning

```sh
tools/fetch_ld/fetch_ld.sh                         # libdaas of the lock into android_daas/libdaas/ (three ABIs; bash 4)
python3 android-drivers-sdk/build_drivers_kit.py   # the drivers_kit (ANDROID_NDK_HOME; blew from the DaaS Build Console:
                                                   # DAAS_BUILDER_URL, or --blew-from <dir>)
python3 platforms/scripts/build_aar.py             # the AAR without Gradle (NDK, cmake, javac, jar, android.jar) -> out/aar/
tests/run_tests.sh                                 # black-box tests, logs in out/tests/
```

Gradle is optional (Android SDK 36, NDK r28c, JDK 21, `local.properties` with `sdk.dir`): `./gradlew
:android_daas:assembleRelease` builds the same AAR, `./gradlew :simple_node:assembleDebug` the example app. The DaaS
Build Console never uses Gradle.

| Tool | Found from |
|---|---|
| Android NDK | `ANDROID_NDK_HOME`, `ANDROID_NDK_ROOT` (`--ndk`); the tests also look in `$ANDROID_HOME/ndk/` |
| `android.jar` | `ANDROID_JAR`, the `android-jar` tool of the builder, `$ANDROID_HOME/platforms/android-*/android.jar` (`--android-jar`) |
| JDK | `javac` and `jar` in `PATH` (Java 11 or later; the AAR is compiled with `--release 11`) |
| blew | the DaaS Build Console (`DAAS_BUILDER_URL`; from outside the LAN of nobile: `ssh -N -L 8095:192.168.2.231:8095 nobile-pub`) |

## Rules

| Area | Rule |
|---|---|
| libdaas | only from the catalog (`tools/fetch_ld/fetch_ld.sh`, SHA-256 of the lock and the published `.sha256`). A new libdaas: the lock (`--verify` gives the SHA-256), the drivers lock (`libdaas`), the kit, `daas-build.yaml` `libdaas_release_ids`, `MANIFEST.json`, docs, CHANGELOG |
| blew | precompiled by the DaaS Build Console (`ext/blew/android_<arch>`), never sources in this repository. A new blew: the paths and SHA-256 of the drivers lock (`build_drivers_kit.py --update-lock`, after reviewing the file), THIRD-PARTY-NOTICES, CHANGELOG |
| API | global, like libdaas: no namespace in android_daas (`tests/auto/t06`); the Java API mirrors `Node` (`native*` in `DaasNode`, its JNI function, a rule in `consumer-rules.pro` when JNI reaches a class or member by name) |
| build | outputs in `out/`, `build/`, `.cxx/` only; ABIs arm64-v8a, armeabi-v7a, x86_64 (the entries of the lock); Android API 30 or later |
| drivers | against `drivers_sdk/include` of the package only (`android-drivers-sdk/libdaas_package.cmake`), with the NDK toolchain; the packages carry them compiled only (`driver_sources` of `platforms/dist.json`) |
| examples | black-box: `examples/simple_node` uses the AAR or the module `:android_daas` only |
| headers | the Sebyone header, a dated line in the Changes list of every source touched |
| commits | on a branch; commit and publication only with the OK of the owner |

## Tests

`tests/run_tests.sh [--network] [--only tNN]`: exit 0 / 1 / 77 = pass / fail / skip, logs in `out/tests/`.

| Test | What | Skips when |
|---|---|---|
| `t01_fetch_ld` | libdaas installed as the lock (`fetch_ld.sh --check`); `--network`: the lock matches the catalog (`--verify`) | no bash 4; libdaas not installed |
| `t02_drivers_kit` | the drivers lock agrees with the libdaas lock, blew has its SHA-256; the kit of every entry (`build_drivers_kit.py --check`) | no `android_daas/drivers_kit/` |
| `t03_aar` | `build_aar.py` into `out/tests/aar/`: the AAR has the manifest, `classes.jar` (`DaasNode`, `Blew`, no `.java`), `jni/<abi>/libandroid_daas_jni.so` for every ABI of the lock with `JNI_OnLoad` and the JNI functions of `DaasNode` and blew | no NDK, `android.jar`, JDK or cmake; libdaas or the kit not installed |
| `t05_packages` | draft packages (`build_dist.py build --draft`, the AAR of t03): MANIFEST.json, SHA256SUMS, the AAR and the example, the compiled kit of every ABI in drivers-sdk (`blew.jar` included), no driver source, no `.java` of blew, no source of android_daas in aar and drivers-sdk, the source package without the developer files | no AAR of t03 |
| `t06_no_namespace` | the C++ of android_daas and of the android-drivers-sdk stays global | never |

There is no `t04`: `examples/simple_node` is a Gradle app, built and run on a device by hand. Manual cases in
`tests/manual/` (`tc-ble.md`, `tc-packages.md`).
