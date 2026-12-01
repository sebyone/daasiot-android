<!-- daas © 2019–2026 Sebyone Srl -->
<!-- Contributors: plogiacco@sebyone.it -->

# Conventions of the daasiot-&lt;target&gt; repositories and of their packages

*The rules shared by the SDK repositories of daas for one target (daasiot-gnu, daasiot-msdn, daasiot-esp32,
daasiot-java): the structure of a repository, the names of files, documents and packages, how to develop in it and
how its packages are built, checked and published. daasiot-msdn is the example where a rule differs by target.*

| Data sheet | |
|---|---|
| **Type** | Conventions |
| **Document version** | 1.0.0 |
| **Applies to** | every daasiot-&lt;target&gt; repository; daasiot-msdn 0.4.2 (libdaas 0.24.11) |
| **Date** | 14/11/2026 |
| **Author** | Paolo Lo Giacco — plogiacco@sebyone.it |
| **Project owner** | Sebyone Srl — [sebyone.it](https://sebyone.it) |
| **License** | MPL-2.0 |
| **Source** | daasiot-msdn, `docs/developers/repo-target-and-tarballs-conventions.md` |

> **In daasiot-android.** `<target>_daas` is `android_daas`, an Android library module (the AAR: the Java API
> `it.sebyone.daas`, its JNI binding, the C++17 `Node`); `<target>-drivers-sdk` is `android-drivers-sdk`; the lock
> entries are `android-arm64-v8a/static`, `android-armeabi-v7a/static` and `android-x86_64/static` (static only, one
> per ABI); libdaas is installed in `android_daas/libdaas/<target>/static/` by `tools/fetch_ld/fetch_ld.sh`; the
> drivers_kit is `android_daas/drivers_kit/<target>/static/` (`libdaas_drv_ble.a`, `libblew.a`, the Java side of blew
> in `java/`, `DRIVERS.txt`), made by `android-drivers-sdk/build_drivers_kit.py` with the NDK and the blew precompiled
> by the DaaS Build Console; the AAR is built with the NDK, javac and `android.jar` by `platforms/scripts/build_aar.py`
> (Gradle is optional, for developers); the scripts are bash and Python (`fetch_ld.ps1` too); the packages are `aar`,
> `drivers-sdk-static` and `src`; the API of `android_daas` is global (no namespace); publication is done by the DaaS
> Build Console (`daas-build.yaml`, SDK 6 of daasiot.com).

---

## 1. Names of the family

| Name | What it is |
|---|---|
| **daas** | Device as a Service: the protocol and the project |
| **libdaas** (daas-api) | the C++ reference library; reaches a daasiot-&lt;target&gt; **only** as the release packages of the catalog https://daasiot.com, installed by `tools/fetch_ld`. No script, build file or document refers to the libdaas sources |
| **daasiot-&lt;target&gt;** | the repository of the SDK of one target: `daasiot-gnu` (GNU/Linux, OpenWrt, MinGW), `daasiot-msdn` (Windows, .NET), `daasiot-esp32`, `daasiot-java` |
| **&lt;target&gt;-daasiot-sdk** | the same SDK as a product name: `msdn-daasiot-sdk`, `gnu-daasiot-sdk`; the prefix is the target, as in the names of the documents (`msdn-daasiot_<code>.md`) and of the drivers kit (`msdn-drivers-sdk`) |
| **&lt;target&gt;_daas** | the component that wraps libdaas for the target (`gnu_daas`, `msdn_daas`) |
| **&lt;target&gt;-drivers-sdk** | the underlay drivers specialized for the target and the kit to write new ones (`gnu-drivers_sdk`, `msdn-drivers-sdk`) |

## 2. Structure of a repository

| Path | Content | Rule |
|---|---|---|
| `VERSION` | `M.m.p` of the repository | the only source of the version |
| `CHANGELOG.md` | Keep a Changelog; `[Unreleased]` then one dated section per version | an entry for every notable change |
| `LICENSE` | MPL-2.0 | |
| `README.md`, `CLAUDE.md` | the repository, the naming of the family; the guidance for the assistant | `CLAUDE.md` never goes into a package |
| `MANIFEST.json` | the repository described from `VERSION` and the locks | written by `build_dist.py manifest` (msdn), `write_manifest.py --kind repo` (gnu): never by hand |
| `<target>_daas/` | the component that wraps libdaas; **`libdaas.lock.json`**, the lock of libdaas | one component, one library: msdn `msdn_daas.vcxproj` → `msdn_daas.dll` (namespace `msdn_daas`), gnu `libgnu_daas.a` |
| `<target>-drivers-sdk/` | the specialized drivers, `libdaas_package.cmake`, **`libdaas-drivers.lock.json`**, `template/`, `tests/` | drivers built only against the headers of the libdaas package (`include/`, `drivers_sdk/include/`) |
| `<target>_daas/libdaas/` | the libdaas packages installed by `fetch_ld` (`<target>/<linkage>/`, `INSTALLED.json`), inside the component that wraps them (gnu: `libdaas/` at the root) | gitignored: run `fetch_ld` after cloning |
| `examples/` | the counterparts of the examples of every target (`nodecli`, a GUI node, the templates) | same commands and same output on every target |
| `docs/` | `shared/` (the documents for users, versioned), `shared/latest/` (their PDFs), `developers/` (the documents for who develops the repository: these conventions) | §4; `developers/` only in the source package |
| `tests/` | `auto/` (black-box, `t<NN>_<name>`), `manual/` (`tc-*.md`, report template), `probe/`, `reports/` | never in a package |
| `tools/` | `fetch_ld/`, `docs_pdf/`, `publisher-sdk/` | the tools a user or a writer needs |
| `platforms/` | `dist.json`, `make_release.*`, `scripts/` (build, stage, pack, manifests) | everything that generates the packages |
| `dist/` | the packages of a version; `dist/stages/`: every intermediate file that assembles them (the staged content of each package, the builds, the logs), kept after the build | gitignored |
| `out/` of every project | build outputs (`out/bin`, `out/obj`) | gitignored; never next to the sources |

**Scripts by target.** daasiot-gnu: bash and Python (the containers have no PowerShell). daasiot-msdn: **PowerShell
(`.ps1`) and Python only, no `.sh`**. A tool with several variants (fetch_ld) keeps one version number for all of
them, shown in its heading, raised at every change of any variant.

## 3. Names of the files

| Item | Name | Example (msdn) |
|---|---|---|
| libdaas lock | `<target>_daas/libdaas.lock.json`: `version`, one entry per `<lib-target>/<linkage>` with its catalog package and SHA-256 | `windows-x64-msvc/static`, `windows-x64-msvc/dynamic` |
| drivers lock | `<target>-drivers-sdk/libdaas-drivers.lock.json`: per entry the `drivers_kit/` (`generic` of the libdaas package, `specialized` of the drivers-sdk) | `inet4 1.0.0`, `inet6 1.0.0` |
| libdaas package | `libdaas-<version>-<system>[-<arch>]-<compiler>-<linkage>.tar.gz` (as the catalog names them) | `libdaas-0.24.11-windows-x64-msvc-static.tar.gz` |
| installed libdaas | `<target>_daas/libdaas/<lib-target>/<linkage>/` | `msdn_daas/libdaas/windows-x64-msvc/dynamic/` |
| driver | folder `<driver>/`, `drv_<driver>.hpp/.cpp`, `<driver>_version.hpp` (`DAAS_DRIVER_VERSION_<DRIVER>`), entry `DAAS_DRIVER(<slot>, ...)` | `ble5t/`, `template/udpx/` |
| driver build | static: `daas_drv_<driver>.lib` / `libdaas_drv_<driver>.a`; dynamic: `<driver>.dll` / `<driver>.so` (+ `.sig` when certified) | `daas_drv_udpx.lib`, `udpx.dll` |
| automated test | `tests/auto/t<NN>_<name>.(ps1\|sh)`, exit 0 / 1 / 77 (pass / fail / skip), `# label: network` | `t06_msdn_daas.ps1` |
| manual test | `tests/manual/tc-<area>.md` | `tc-packages.md` |
| source header | `daas © 2019–2026 Sebyone Srl`, `File: <name>` + description, MPL-2.0 notice, `Contributors:`, `Changelog:` with dated lines `YYYY-MM-DD  plogiacco@sebyone.it  <what>` | every source |
| Markdown header | two HTML comments: `<!-- daas © 2019–2026 Sebyone Srl -->`, `<!-- Contributors: ... -->` | every `.md` |

## 4. Documents

| Document | Name | PDF in `docs/shared/latest/` |
|---|---|---|
| presentation | `<target>-daasiot_<MMMmmmpp>.md` | `<target>-daasiot.pdf` |
| developers guide | `<target>-daasiot-devel_<MMMmmmpp>.md` | `<target>-daasiot-devel.pdf` |
| driver guide | `<target>-drivers-sdk_<MMMmmmpp>.md` | `<target>-drivers-sdk.pdf` |
| API reference | `<target>-daasiot_refs_<MMMmmmpp>.md` | **`<target>-daasiot_refs_<MMMmmmpp>.pdf`: it keeps the code** |
| toolchain | `<target>-toolchain.md` (no code: it does not depend on the version) | `<target>-toolchain.pdf` |

- `<MMMmmmpp>` is the code of `VERSION`: 0.4.2 → `00000402`. When the version changes the versioned documents are
  renamed; `build_dist.py` refuses a document of `docs/shared/` with another code, or a PDF older than its `.md`.
- The PDFs come from `tools/docs_pdf/md2pdf.py` (A4, Chrome/Edge), which drops the code from the name except for
  `*_refs_<code>`. The packages carry the PDFs, the publisher uploads them as `<prefix>-<version>-<stem>.pdf`.
- A document starts with the logo, the data sheet (code, type, version of the document, version of the project,
  applies to, status, date, author, owner, site, language, license, source) and a summary; it ends with its history.
- English, terse, tables for layouts and lists of values. The API reference is updated with every change of the API
  of the component.

## 5. Development

| Step | Rule |
|---|---|
| libdaas | `tools/fetch_ld` (msdn: `fetch_ld.py` or `fetch_ld.ps1`) installs the packages of the lock from the catalog, checks the SHA-256 against the lock and the published `<file>.sha256`. A new libdaas: `fetch_ld.py --latest --update-lock` (or `--version <v>`), then the drivers lock, `MANIFEST.json`, the docs, the CHANGELOG |
| build | outputs in `out/` only. msdn: MSBuild for the wrapper (`.vcxproj`, C++/CLI, `Release\|x64` and `Debug\|x64` both with the release CRT `/MD`, never `/MDd`: libdaas is a Release build), `dotnet build` for the .NET projects (they reference the prebuilt wrapper), CMake for the drivers |
| platform definitions | those of the libdaas package (`MANIFEST.json`, `platform_defs`); msdn: `WINDOWS_BUILD;MSVC_BUILD;_DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR` |
| drivers | the contract of `drivers_sdk/` of the package (`idriver_t`, `ifuri_t`, `DAAS_DRIVER`); static: a free slot of libdaas (`lora zigbee uartx mqtt5 legacy ble ble5t`), which serves the link of the slot, linked before `daas_nodrivers`; dynamic: a module with `EXPORT_DRIVER`, any link (user links 0x8000..0x8003), loaded from `drivers/`; rebuilt for every libdaas version (driver ABI) |
| tests | black-box, separate processes, fixed ports; `run_tests.(ps1\|sh) [-Network] [-Only ...]`; a test that cannot run here skips (77) |
| examples | counterparts of the other targets: same commands, same output (`[event] <name> din <din>`, `Option set!`, ...); every example has its own version `M.m.p`, independent of the repository (msdn: `<Version>` of its `.csproj`, shown in its banner or title and by its version command), and its changelog in the header of its main source |
| changes | a CHANGELOG entry for every notable change; a dated changelog line in every source header touched; the API reference with every API change; `CLAUDE.md` "Known state" when a pitfall appears or disappears |
| secrets | never in git, never in a package: `tools/publisher-sdk/publisher-sdk.conf` (API key), `*.key`, `*.pfx` |
| commits | on a branch; publication and commit only with the explicit OK of the owner |

## 6. Packages

### 6.1 Names and format

| Package | Name (msdn) | gnu |
|---|---|---|
| binary, one per `<target>/<linkage>` of the lock | `daasiot-msdn-<version>-win-x64-<linkage>.zip` | `daasiot-gnu-<version>-<target>-<linkage>.tar.gz` |
| drivers kit, one per linkage | `daasiot-msdn-<version>-drivers-sdk-win-x64-<linkage>.zip` | (in `drivers_kit/` of the binary package) |
| sources | `daasiot-msdn-<version>-src.zip` | `daasiot-gnu-<version>-src.tar.gz` |

The format follows the target: `.zip` on Windows, `.tar.gz` elsewhere. Every package holds one folder with its own
name; next to it `<package>.<ext>.sha256` (`<hash>  <file>`).

### 6.2 What decides what is built

1. **The locks**: one binary package per entry of `libdaas.lock.json`, with the drivers of the drivers lock; a
   libdaas package that is not an entry (version, SHA-256) or a missing driver stops the build.
2. **`platforms/dist.json`**: the names, the layouts, the examples built and those shipped as sources, what the
   source package leaves out (`src_exclude`), the secrets.
3. **`VERSION`**: the version in every name, manifest and document code.

### 6.3 Layout of the binary package (msdn)

| Path | Content |
|---|---|
| `README.md`, `LICENSE`, `CHANGELOG.md`, `VERSION`, `MANIFEST.json`, `SHA256SUMS` | always |
| `msdn_daas/` | the component built (`msdn_daas.dll`, one C++/CLI assembly, namespace `msdn_daas`; `Ijwhost.dll`; dynamic: `daas.dll`, `drivers/`), `msdn_daas.ini`, `libdaas.lock.json`, `libdaas/` (version, licence, drivers, manifest of the libdaas package), `drivers_kit/DRIVERS.txt` |
| `tools/fetch_ld/` | `fetch_ld.ps1`: the libdaas of the lock from the catalog |
| `examples/<example>/` + `binary/` | the sources and the program built in Release on the package (nodecli, nodegui) |
| `examples/msdn_templates/` | sources only: the templates are never compiled for a package |
| `docs/` | the PDFs of `docs/shared/latest/` |

### 6.4 Layout of the drivers-sdk package (msdn)

`README.md` written for the linkage, `libdaas.lock.json` with only its entry, `tools/fetch_ld/fetch_ld.ps1`,
`msdn-drivers-sdk/` (`libdaas_package.cmake`, the drivers lock, `template/` with the UDPX template driver and a C++
node, `ble5t/`, `ble5t_winrt/`, `tests/`), `docs/` (driver guide, toolchain, API reference, developers guide),
`LICENSE`, `CHANGELOG.md`, `VERSION`, `MANIFEST.json`
(`variant` `drivers-sdk`), `SHA256SUMS`.

### 6.5 The source package

The files of git (tracked, or new and not ignored) without: `.git*`, `tests/`, `platforms/`, `tools/publisher-sdk/`,
`dist/`, `msdn_daas/libdaas/`, `CLAUDE.md`, build outputs, keys, and Python (every source released builds with the
toolchain of the target alone; libdaas comes from `tools/fetch_ld/fetch_ld.ps1`, on gnu `fetch_ld.sh`).

### 6.6 MANIFEST.json of a package

`manifest_version` 2, `product`, `version`, `file_name`, `file_format`, `variant` (`static`, `dynamic`, `src`,
`drivers-sdk`), `target`, `linkage`, `libdaas`, `libdaas_archs` (the catalog architecture codes: the publisher links
the libdaas release), `lock_key`, `drivers`, `draft`, `commit` (`+modified` for a working tree with changes),
`built`, `build_host`, `tests`, and for the published packages the `api` object of the publisher API (`readme`,
`chips`, `requires`, `install`, `sdk_id`, `release_id`), one key per line.

### 6.7 Integrity

SHA-256 only: the `.sha256` of every package and `SHA256SUMS` of every file inside it. The packages are not signed
(no `tools/library_signing` in a daasiot-&lt;target&gt;). Only the dynamic driver modules may carry a detached
signature `<module>.sig`, verified by a libdaas built with `LIBRARY_SIGNATURE`.

## 7. Release procedure

| Step | msdn | gnu |
|---|---|---|
| 1. version | `VERSION`, `CHANGELOG.md` (dated section), rename the versioned documents (`_<MMMmmmpp>`), their history, regenerate the PDFs | same |
| 2. libdaas | `tools\fetch_ld\fetch_ld.ps1 -Verify`, `-Check` | `fetch_ld.sh --verify`, `--check` |
| 3. tests | `tests\run_tests.ps1`, the wrapper, nodecli and the probe built | `ctest -L auto` in the container |
| 4. packages | `platforms\make_release.ps1 win-x64 -NoPublish`: for every entry of the lock, `build_dist.py build` (wrapper, binary package with `binary/` of the examples, sources) and `drivers-sdk`, then `manifest` and `verify` of every package | `platforms/make_release.sh x86_64 --no-publish` |
| 5. manual cases | `tests/manual/` touched by the release, report in `tests/manual/reports/` | same |
| 6. publication | `platforms\make_release.ps1 win-x64` or `tools\publisher-sdk\publish_sdk.ps1 release`: one SDK release per version, the primary entry as its box, the other packages as attachments, the PDFs; `-DryRun` first | `publish_sdk.sh` |
| 7. git | commit, tag `vX.Y.Z` | same |

A draft package (`--draft`: the checks are warnings) is for looking at a layout; it never goes into `dist/` and the
publisher refuses it.

## 8. History

| Version | Date | Changes |
|---|---|---|
| 1.0.0 | 14/11/2026 | Creation: structure, names, documents, development, packages (binary with the Release programs of the examples, drivers-sdk per linkage, sources), integrity, release procedure. |
