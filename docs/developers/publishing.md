<!-- daas © 2019–2026 Sebyone Srl -->
<!-- Contributors: Lorenzo Grillo -->

# Publishing daasiot-android

The release procedure of daasiot-android, as §7 of [repo-target-and-tarballs-conventions.md](repo-target-and-tarballs-conventions.md).
Publication and commits need the explicit OK of the owner.

## Packages

`platforms/scripts/build_dist.py build` (from `platforms/dist.json`), into `dist/`:

| Package | For |
|---|---|
| `daasiot-android-<v>-aar.tar.gz` | the AAR of android_daas made by `platforms/scripts/build_aar.py` (`android_daas-<v>-release.aar`: the Java API `it.sebyone.daas` and the Java side of blew compiled, `jni/<abi>/libandroid_daas_jni.so` of every ABI of the lock with libdaas, its drivers and the BLE driver on blew), `examples/simple_node/`, the PDFs; the primary package of the release |
| `daasiot-android-<v>-drivers-sdk-static.tar.gz` | the drivers_kit of every ABI, compiled (`android_daas/drivers_kit/`: `libdaas_drv_ble.a`, `libblew.a`, `blew.jar`, the Java side of blew compiled against `android.jar`), `android_daas/libdaas.cmake` and the lock, `tools/fetch_ld/`, the template and the CMake files of a new driver: never the sources of the specialized drivers (`driver_sources` of `dist.json`, checked by `verify`) nor the Java sources of blew |
| `daasiot-android-<v>-src.tar.gz` | the sources (without `android-drivers-sdk/ble/`, `tests/`, `platforms/`, `CLAUDE.md`, `daas-build.yaml`, `docs/developers/`, Python, libdaas, the kit) |

Every package is one folder with its own name, `MANIFEST.json` and `SHA256SUMS`, with `<package>.tar.gz.sha256` next
to it. Intermediate files stay in `dist/stages/`. A `--draft` build turns the checks into warnings and leaves the
packages in `dist/stages/draft/`: never published. `build` takes the AAR from `out/aar/` (or `--aar <file>`).

## Procedure

| Step | Command / action |
|---|---|
| 1. version | `VERSION` (M.m.p), `daas-build.yaml` `versione`; `CHANGELOG.md`: `[Unreleased]` becomes the dated section; rename the versioned documents (`_<MMMmmmpp>`), add their history row, `python3 tools/docs_pdf/md2pdf.py docs/shared/*.md` |
| 2. libdaas | `tools/fetch_ld/fetch_ld.sh --verify` and `--check`; `python3 android-drivers-sdk/build_drivers_kit.py` (`--check`) |
| 3. AAR | `python3 platforms/scripts/build_aar.py --out out/aar` |
| 4. tests | `tests/run_tests.sh --network` |
| 5. packages | `platforms/make_release.sh` (steps 2–5: `build_dist.py manifest`, `build`, `verify`) |
| 6. manual cases | the cases of `tests/manual/` touched by the release (BLE between two nodes, packages), report in `tests/manual/reports/` |
| 7. publication | the DaaS Build Console (`daas-build.yaml`, `platforms/daas_builder.sh`): one SDK release per version on daasiot.com (`sdk_id` 6), the aar package as primary entry, the others as attachments, the PDFs |
| 8. git | commit, tag `vX.Y.Z` |

## The DaaS Build Console

`daas-build.yaml` at the root declares how the builder makes and publishes the packages: libdaas from the catalog,
blew as ext-dep, the tools of its Debian VM (`android-ndk`, `jdk`, `android-platform`: no Gradle, no Android SDK), the
script (`platforms/daas_builder.sh`: `fetch_ld.sh`, `build_drivers_kit.py`, `build_aar.py`, `build_dist.py
manifest/build/verify`), the files produced and the publication (`pubblica`, with the `libdaas_release_ids` of the
static Android libdaas releases). Keep its `versione` equal to `VERSION`.
