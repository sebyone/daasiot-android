<!-- daas © 2019–2026 Sebyone Srl -->
<!-- Contributors: Lorenzo Grillo -->

# tc-packages — the packages of a release

On a machine without a checkout of daasiot-android, from the files of `dist/`.

| Case | Steps | Expected |
|---|---|---|
| TC-PKG-01 | `sha256sum -c <package>.tar.gz.sha256` (`shasum -a 256 -c` on macOS), extract, `sha256sum -c SHA256SUMS` | every file OK |
| TC-PKG-02 | aar package: a new Android Studio app (minSdk 30), the AAR in `libs/`, `implementation(files("libs/android_daas-<v>-release.aar"))`, the snippet of README.md | builds and runs on a device of each ABI (arm64-v8a, armeabi-v7a) and on an x86_64 emulator; `DaasNode.create()` and `start()` succeed |
| TC-PKG-03 | aar package: `examples/simple_node/` built against the AAR | the app starts the node with BLE and INET4 |
| TC-PKG-04 | aar package: the app with R8 (`minifyEnabled true`) | the rules of `proguard.txt` keep the classes JNI reaches: no `NoSuchMethodError` / `ClassNotFoundException` |
| TC-PKG-05 | drivers-sdk package: `tools/fetch_ld/fetch_ld.sh`, the template built with `android-drivers-sdk/CMakeLists.txt` and the NDK | the template builds against `drivers_sdk/include`; the compiled kit of every ABI is there; no driver source, no `.java` of blew |
| TC-PKG-06 | src package: `tools/fetch_ld/fetch_ld.sh`, `./gradlew :android_daas:assembleRelease` | builds without BLE (no kit) or reports the missing kit clearly |
