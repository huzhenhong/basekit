# Workflows Manual

This document is the standard operating manual for this workspace.

Paths used below:

- `BASEKIT=/workspace/basekit`
- `APP=/workspace/app_project`
- `CONAN=/root/.local/bin/conan`

Assumptions:

- Conan 2.x is installed
- compiler is GCC 13 in this environment
- C++ standard is fixed at `17`

Operational split:

- `conan install` prepares dependencies and the generated toolchain
- `cmake` performs local configure and build
- `conan create` is reserved for package creation and package validation

Passthrough layering:

- author-facing passthrough headers live under `include/basekit/ext/`
- local and normal install-tree target usage relies on exported `INTERFACE proxy` targets
- Conan package mode uses `basekitExtras.cmake` as a fallback bridge for pure passthrough targets

Local optional targets:

- `BASEKIT_BUILD_EXAMPLES=ON` enables `examples/`
- `BASEKIT_BUILD_TESTS=ON` enables Catch2-based `tests/`
- `BASEKIT_BUILD_BENCHMARKS=ON` enables Google Benchmark targets under `benchmark/`

For app-side quick commands and consumer-specific notes, see:

- [/workspace/app_project/README.md](/workspace/app_project/README.md)

## 1. Release Mode

Purpose:

- verify `basekit` package creation
- consume `basekit` from Conan cache
- validate reproducible package-based builds

### 1.1 Build and package basekit

```bash
cd /workspace/basekit
/root/.local/bin/conan create . --build=missing -s compiler.cppstd=17
```

Expected result:

- `basekit/0.1.0` is exported to Conan cache
- `basekit` shared libraries are packaged
- `test_package` passes
- packaged passthrough targets `basekit::cli11`, `basekit::fmt`, and `basekit::tracy` are provided through `basekitExtras.cmake`
- packaged consumers can also include `basekit/ext/bk_cli11.h`, `basekit/ext/bk_fmt.h`, and `basekit/ext/bk_tracy.h`

### 1.2 Consume basekit from app_project

If `basekit` was previously registered as editable, remove it first:

```bash
/root/.local/bin/conan editable remove /workspace/basekit
```

Then install and build:

```bash
cd /workspace/app_project
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
ctest --test-dir build/conan/Release --output-on-failure
```

If `basekit` was rebuilt or recreated with package-content changes, do not reuse an old app build tree blindly. Rerun both:

```bash
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
```

This is required to refresh Conan-generated CMake metadata, including packaged passthrough targets bridged by `basekitExtras.cmake`.

Expected result:

- dependency graph shows `basekit/0.1.0` from cache, not editable
- `app_project_demo` builds successfully
- tests pass

### 1.3 When to use release mode

- CI package validation
- binary reproducibility checks
- pre-release verification
- validating cache-only consumers

## 2. Editable Mode

Purpose:

- allow `app_project` to consume `basekit` directly from source
- preserve IDE code navigation into `basekit`
- avoid repeated `conan create` during joint development

### 2.1 Register basekit as editable

```bash
cd /workspace/basekit
/root/.local/bin/conan editable add . --name=basekit --version=0.1.0 -of build
```

### 2.2 Prepare local basekit build output

This step is required because editable mode must know both:

- source headers
- local compiled shared libraries

Run:

```bash
cd /workspace/basekit
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
```

### 2.3 Build app_project against editable basekit

```bash
cd /workspace/app_project
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
ctest --test-dir build/conan/Release --output-on-failure
```

Expected result:

- Conan dependency graph shows `basekit/0.1.0 - Editable`
- generated Conan CMake metadata points into `/workspace/basekit/include`
- generated Conan CMake metadata points into `/workspace/basekit/build/conan/Release/lib`
- generated Conan CMake metadata points into `/workspace/basekit/build/conan/Release/src/.../generated`
- passthrough targets continue to resolve from the editable source tree aliases
- passthrough headers continue to be available from `include/basekit/ext/`

### 2.4 Development loop

When editing `basekit` code:

```bash
cd /workspace/basekit
cmake --build build/conan/Release

cd /workspace/app_project
cmake --build build/conan/Release
ctest --test-dir build/conan/Release --output-on-failure
```

If only headers changed and no library relink is needed, `app_project` may be enough to rebuild, but the safe standard flow is the two-step rebuild above.

### 2.5 Disable editable mode

```bash
/root/.local/bin/conan editable remove /workspace/basekit
```

Use this when switching back to release/package validation.

### 2.6 When to use editable mode

- simultaneous `basekit` and `app_project` development
- debugging SDK behavior inside consumer app
- IDE navigation into SDK implementation

## 3. Deploy Mode

Purpose:

- generate a runnable application bundle
- include executable, config files and `basekit` shared libraries

### 3.1 Generate deploy bundle

```bash
cd /workspace/app_project
./deploy.sh
```

This script runs:

- `conan install`
- `cmake configure`
- `cmake build`
- `cmake --install`

### 3.2 Output layout

```text
/workspace/app_project/deploy
├── bin/
│   └── app_project_demo
├── lib/
│   ├── libbasekit_core.so*
│   ├── libbasekit_log.so*
│   ├── libbasekit_xlog.so*
│   └── libbasekit_config.so*
└── share/app_project/
    ├── appsettings.json
    └── appsettings.toml
```

### 3.3 Run deployed bundle

```bash
/workspace/app_project/deploy/bin/app_project_demo
```

Expected behavior:

- executable starts from deploy directory
- config is loaded from `../share/app_project`
- runtime linker resolves `basekit` libs from `../lib`

### 3.4 When to use deploy mode

- QA handoff
- smoke testing outside the build tree
- packaging validation before release

## 4. Standard Commands Summary

### 4.1 basekit release package

```bash
cd /workspace/basekit
/root/.local/bin/conan create . --build=missing -s compiler.cppstd=17
```

### 4.2 basekit editable registration

```bash
cd /workspace/basekit
/root/.local/bin/conan editable add . --name=basekit --version=0.1.0 -of build
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
```

### 4.3 app_project packaged consumption

```bash
cd /workspace/app_project
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
ctest --test-dir build/conan/Release --output-on-failure
```

### 4.4 app_project deploy

```bash
cd /workspace/app_project
./deploy.sh
```

### 4.5 basekit local examples, tests, and benchmarks

```bash
cd /workspace/basekit
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release -DBASEKIT_BUILD_EXAMPLES=ON -DBASEKIT_BUILD_TESTS=ON -DBASEKIT_BUILD_BENCHMARKS=ON
cmake --build build/conan/Release
ctest --test-dir build/conan/Release --output-on-failure
```

### 4.6 Refresh consumer metadata after a basekit package update

When a package-mode consumer starts failing after `basekit` changed, refresh both Conan and CMake metadata:

```bash
cd /workspace/app_project
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
```

Typical symptoms of stale metadata:

- consumer still sees an older `basekit` package revision
- packaged passthrough targets such as `basekit::cli11` do not resolve as expected
- newly added passthrough headers under `basekit/ext/` are missing from the consumer build tree

Example targets now include:

- `basekit_example_core`
- `basekit_example_log`
- `basekit_example_config`
- `basekit_example_xlog`
- `basekit_example_fmt`
- `basekit_example_cli11`
- `basekit_example_tracy`
- `basekit_example_all`

Test targets now include:

- `basekit_test_core`
- `basekit_test_log`
- `basekit_test_config`
- `basekit_test_xlog`
- `basekit_test_fmt`
- `basekit_test_cli11`
- `basekit_test_tracy`
- `basekit_test_all`

Benchmark targets now include:

- `basekit_benchmark_log`
- `basekit_benchmark_xlog`

### 4.6 basekit local development script

```bash
cd /workspace/basekit
./scripts/dev_build.sh
./scripts/dev_build.sh debug
./scripts/dev_build.sh both
```

Defaults:

- default mode is `release`
- `BUILD_EXAMPLES`, `BUILD_TESTS`, and `BUILD_BENCHMARKS` default to `ON`

Example override:

```bash
BUILD_TESTS=OFF BUILD_BENCHMARKS=OFF ./scripts/dev_build.sh debug
```

## 5. Troubleshooting

### 5.1 `basekit` still resolves from cache during editable development

Check:

```bash
/root/.local/bin/conan editable list
```

You should see:

```text
basekit/0.1.0
```

If not, re-run:

```bash
cd /workspace/basekit
/root/.local/bin/conan editable add . --name=basekit --version=0.1.0 -of build
```

### 5.2 editable mode cannot find `basekit` libraries

Usually means local editable output was not built yet.

Fix:

```bash
cd /workspace/basekit
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
```

### 5.3 wrong C++ standard in Conan profile

Use explicit override:

```bash
-s compiler.cppstd=17
```

Do not rely on an incompatible default profile.

### 5.4 app binary cannot find config files

The app checks both:

- executable directory
- `../share/app_project`

If deploy execution still fails, verify:

```bash
find /workspace/app_project/deploy -maxdepth 3 -type f | sort
```

### 5.5 switch cleanly from editable back to packaged mode

```bash
/root/.local/bin/conan editable remove /workspace/basekit
cd /workspace/basekit
/root/.local/bin/conan create . --build=missing -s compiler.cppstd=17
cd /workspace/app_project
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
```

### 5.6 Tracy example or Tracy test does not configure

Check that Tracy was installed through Conan during the local install step.

Re-run:

```bash
cd /workspace/basekit
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release -DBASEKIT_BUILD_EXAMPLES=ON -DBASEKIT_BUILD_TESTS=ON
```

If needed, build only the Tracy targets:

```bash
cmake --build build/conan/Release --target basekit_example_tracy basekit_test_tracy
ctest --test-dir build/conan/Release --output-on-failure -R tracy
```

## 6. Operational Recommendation

Use this standard policy:

- local SDK development: `conan install` + `cmake` in editable mode
- CI and release validation: release mode
- handoff and runtime smoke testing: deploy mode

## 7. CI Scripts

Available CI-oriented scripts:

- `scripts/ci/basekit_create.sh`
- `scripts/ci/app_packaged.sh`
- `scripts/ci/app_editable.sh`
- `scripts/ci/app_deploy.sh`
- `scripts/ci/all.sh`

Supported environment variables:

- `BASEKIT_DIR`
- `APP_PROJECT_DIR`
- `CONAN_BIN`
- `CPPSTD`

Example:

```bash
cd /workspace/basekit
BASEKIT_DIR=/workspace/basekit \
APP_PROJECT_DIR=/workspace/app_project \
CONAN_BIN=/root/.local/bin/conan \
CPPSTD=17 \
./scripts/ci/all.sh
```

GitHub Actions example:

- `.github/workflows/ci.yml`

The app-side jobs in that workflow are intentionally skip-safe when `app_project` is not checked out as a sibling directory.

## 8. Clean Workspace

If local generated files become stale, use:

```bash
cd /workspace/basekit
./scripts/clean.sh
```

This removes only workspace-generated artifacts such as:

- `build/`
- `deploy/`
- generated `CMakeUserPresets.json`
- `test_package/build`

It does not remove the Conan cache under `~/.conan2`.
