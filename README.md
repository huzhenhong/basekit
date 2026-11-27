# basekit / app_project Final Guide

## 1. Overview

This workspace contains a Conan 2.x based three-layer C++ architecture:

```text
app_project
  -> basekit
    -> third-party dependencies managed by Conan
```

Projects:

- `basekit`: reusable SDK-style base library, split into multiple components, packaged by Conan.
- `/workspace/app_project`: business-side consumer project, version source of truth, consumes `basekit` via Conan only.

Technology choices:

- CMake >= 3.23
- Conan 2.x
- C++17
- shared libraries by default

## 2. Architecture Rules

Rules enforced by the current layout:

- Business code in `app_project` does not include or link third-party libraries directly.
- `app_project` only uses `find_package(basekit REQUIRED CONFIG)`.
- `basekit` owns third-party integration and abstraction boundaries.
- `basekit` uses version ranges for third-party requirements.
- `app_project` locks exact dependency versions with Conan overrides.
- `basekit` supports both packaged consumption and Conan editable consumption.

## 3. basekit Structure

Current structure:

```text
/workspace/basekit
├── CMakeLists.txt
├── conanfile.py
├── cmake/
│   └── basekitConfig.cmake.in
├── include/basekit/
│   ├── core/version.h
│   ├── log/logger.h
│   ├── xlog/xlog.h
│   └── config/config_store.h
├── examples/
├── tests/
├── src/
│   ├── core/
│   ├── log/
│   ├── xlog/
│   └── config/
└── test_package/
```

Components:

- `basekit::core`
  - base utilities and stable shared definitions
  - currently exports `version_string()`
- `basekit::log`
  - log facade over Quill
  - public headers do not expose Quill or fmt
- `basekit::xlog`
  - ultra-low-latency async logging (absorbed from the in-house xlog project, a fmtlog-derived design)
  - caller threads only binary-encode arguments into per-thread lock-free queues; a background thread decodes and formats them later
  - macro API (`BK_XLOG_INFO` and friends) with compile-time level stripping, once-per-call-site and rate-limited variants
  - public headers use fmt format strings via `basekit/ext/bk_fmt.h` (fmt is an officially exposed passthrough dependency)
  - x86/x64 only (timestamps rely on `rdtsc`)
- `basekit::config`
  - configuration facade over `toml++` and `nlohmann_json`
  - public headers expose only `ConfigStore`
- `basekit::fmt`
  - passthrough interface target for `fmt`
- `basekit::cli11`
  - passthrough interface target for `CLI11`
- `basekit::tracy`
  - passthrough interface target for Tracy instrumentation

Passthrough layering:

- official consumer headers live under `include/basekit/ext/`
  - `basekit/ext/bk_cli11.h`
  - `basekit/ext/bk_fmt.h`
  - `basekit/ext/bk_tracy.h`
- source-tree and normal install-tree usage rely on exported CMake `INTERFACE proxy` targets
  - `basekit::cli11`
  - `basekit::fmt`
  - `basekit::tracy`
- Conan package consumption keeps `basekitExtras.cmake` as a fallback bridge for these pure passthrough targets

Packaged passthrough targets:

- `basekit::fmt`
- `basekit::cli11`
- `basekit::tracy`

These three are not exported as normal Conan library components. In packaged consumption they are bridged by `basekitExtras.cmake`, which is installed with the SDK and automatically included by Conan/CMakeDeps. The purpose is to keep package-mode consumers stable even though these targets are pure interface aliases over third-party dependencies.

Recommended usage rule:

- consumer code should prefer `#include <basekit/ext/bk_*.h>` over directly including third-party passthrough headers
- local builds should see exported `INTERFACE proxy` targets first
- package-mode consumers should treat `basekitExtras.cmake` as the compatibility fallback layer, not the primary authoring surface

Local development folders:

- `examples/`
  - usage-focused demos such as `core.cpp`, `log.cpp`, `config.cpp`, `xlog.cpp`, `fmt.cpp`, `cli11.cpp`, `tracy.cpp`
- `tests/`
  - Catch2-based local tests such as `test_core.cpp`, `test_log.cpp`, `test_config.cpp`, `test_xlog.cpp`, `test_fmt.cpp`, `test_cli11.cpp`, `test_tracy.cpp`
- `benchmark/`
  - Google Benchmark targets, currently including `log_benchmark.cpp` and `xlog_benchmark.cpp`

Packaging behavior:

- exports CMake package config
- exports Conan components for real SDK libraries: `core`, `log`, `xlog`, `config`
- exports and installs `INTERFACE proxy` passthrough targets for local and normal install-tree use
- installs `basekitExtras.cmake` to bridge pure passthrough targets in package mode
- builds shared libraries by default
- supports Linux and Windows-oriented shared library design

## 4. Consumer Project

The business-side consumer project lives at:

- [/workspace/app_project/README.md](/workspace/app_project/README.md)

Its local documentation covers:

- app-side structure and responsibilities
- packaged consumption
- editable consumption
- deploy usage

## 5. Dependency Strategy

`basekit` uses ranges:

- `fmt/[>=10 <12]`
- `quill/[>=8 <10]`
- `tomlplusplus/[>=3 <4]`
- `nlohmann_json/[>=3.11 <4]`
- `cli11/[>=2.4 <3]`
- `tracy/[>=0.13 <0.14]`

`app_project` remains the version source of truth and locks exact versions on the consumer side. See:

- [/workspace/app_project/README.md](/workspace/app_project/README.md)

## 6. Verified State

This workspace has already been verified end-to-end:

- `basekit` can be built and packaged with `conan create`
- `basekit/test_package` passes
- local `examples/` and `tests/` configure and build inside the main workspace
- local `benchmark/` configures and builds inside the main workspace
- Tracy example and Tracy test both build and pass
- `app_project` side workflows have been verified separately

## 7. Build Policy

Use this split consistently:

- `conan install`: resolve dependencies and generate the CMake toolchain
- `cmake`: configure and build local binaries
- `conan create`: package, test and publish the SDK artifact

For day-to-day development, prefer explicit `cmake` commands after `conan install` instead of using `conan build` as the main entrypoint.

Important package refresh rule:

- if `basekit` package contents change, package consumers should rerun `conan install` and then rerun `cmake configure`
- this is especially important for packaged passthrough targets such as `basekit::cli11`, `basekit::fmt`, and `basekit::tracy`

## 8. Standard Manual

The detailed operational guide is in:

- [docs/WORKFLOWS.md](/workspace/basekit/docs/WORKFLOWS.md)
- [/workspace/app_project/README.md](/workspace/app_project/README.md)

It covers:

- release mode
- editable mode
- deploy mode
- common diagnostics

## 9. Recommended Daily Use

Use local examples and tests when:

- validating module-level usage snippets
- smoke testing passthrough dependencies such as `fmt`, `CLI11`, and Tracy
- debugging SDK behavior without leaving the `basekit` workspace

Use the local development build script when:

- switching quickly between `Release` and `Debug`
- keeping `examples/`, `tests/`, and `benchmark/` aligned with local Conan/CMake output

Entry point:

- [scripts/dev_build.sh](/workspace/basekit/scripts/dev_build.sh)

## 10. CI

CI entrypoints now exist under:

- [scripts/ci/basekit_create.sh](/workspace/basekit/scripts/ci/basekit_create.sh)
- [scripts/ci/app_packaged.sh](/workspace/basekit/scripts/ci/app_packaged.sh)
- [scripts/ci/app_editable.sh](/workspace/basekit/scripts/ci/app_editable.sh)
- [scripts/ci/app_deploy.sh](/workspace/basekit/scripts/ci/app_deploy.sh)
- [scripts/ci/all.sh](/workspace/basekit/scripts/ci/all.sh)

GitHub Actions example workflow:

- [.github/workflows/ci.yml](/workspace/basekit/.github/workflows/ci.yml)

Local cleanup helper:

- [scripts/clean.sh](/workspace/basekit/scripts/clean.sh)

Important note:

- `basekit` lives in this repository
- `app_project` is a sibling project at `/workspace/app_project`
- the workflow skips app-side jobs if that sibling directory is not present in the CI workspace
