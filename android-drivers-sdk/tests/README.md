<!-- daas © 2019–2026 Sebyone Srl -->
<!-- Contributors: Lorenzo Grillo -->

# tests of the android-drivers-sdk

- **Build of every driver for every entry**: `build_drivers_kit.py` builds every target of `../CMakeLists.txt`
  (`ble`, `template`) with the NDK for every ABI of the drivers lock (arm64-v8a, armeabi-v7a, x86_64), static
  archives, against the headers of the libdaas package of the entry.
- **Black-box**: `tests/auto/t02_drivers_kit.sh` (the locks and the kit of every entry), `t03_aar.sh` (the BLE driver
  and blew linked into `libandroid_daas_jni.so` of every ABI, the Java side of blew compiled into the AAR) and
  `t05_packages.sh` (the kit compiled in the drivers-sdk package with `blew.jar`, no driver source, no `.java` of blew) of the
  repository.
- **Two nodes**: `tests/manual/tc-ble.md` of the repository.

There is no simulated medium for BLE: blew is precompiled and talks to the Android BLE stack through its Java side;
the emulator has no Bluetooth.
