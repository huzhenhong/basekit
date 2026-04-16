#!/usr/bin/env bash
set -euo pipefail

BASEKIT_DIR="${BASEKIT_DIR:-/workspace/basekit}"
APP_PROJECT_DIR="${APP_PROJECT_DIR:-/workspace/app_project}"
CONAN_BIN="${CONAN_BIN:-/root/.local/bin/conan}"
CPPSTD="${CPPSTD:-17}"

require_dir() {
    local dir="$1"
    if [[ ! -d "${dir}" ]]; then
        echo "required directory not found: ${dir}" >&2
        exit 1
    fi
}

require_file() {
    local path="$1"
    if [[ ! -f "${path}" ]]; then
        echo "required file not found: ${path}" >&2
        exit 1
    fi
}

print_section() {
    printf '\n[%s]\n' "$1"
}

ensure_conan() {
    require_file "${CONAN_BIN}"
}

cmake_configure() {
    local project_dir="$1"
    local build_dir="${project_dir}/build/conan/Release"
    cmake \
        -S "${project_dir}" \
        -B "${build_dir}" \
        -DCMAKE_TOOLCHAIN_FILE="${build_dir}/generators/conan_toolchain.cmake" \
        -DCMAKE_POLICY_DEFAULT_CMP0091=NEW \
        -DCMAKE_BUILD_TYPE=Release
}

cmake_build() {
    local project_dir="$1"
    cmake --build "${project_dir}/build/conan/Release"
}

basekit_create() {
    print_section "basekit create"
    (cd "${BASEKIT_DIR}" && "${CONAN_BIN}" create . --build=missing -s "compiler.cppstd=${CPPSTD}")
}

basekit_editable_add() {
    print_section "basekit editable add"
    (cd "${BASEKIT_DIR}" && "${CONAN_BIN}" editable add . --name=basekit --version=0.1.0 -of build)
}

basekit_editable_remove() {
    print_section "basekit editable remove"
    (cd "${BASEKIT_DIR}" && "${CONAN_BIN}" editable remove . || true)
}

basekit_editable_prepare() {
    print_section "basekit editable prepare"
    (
        cd "${BASEKIT_DIR}"
        "${CONAN_BIN}" install . -of build -s "compiler.cppstd=${CPPSTD}" --build=missing
        cmake_configure "${BASEKIT_DIR}"
        cmake_build "${BASEKIT_DIR}"
    )
}

app_install_build_test() {
    print_section "app install/build/test"
    (
        cd "${APP_PROJECT_DIR}"
        "${CONAN_BIN}" install . -of build -s "compiler.cppstd=${CPPSTD}" --build=missing
        cmake_configure "${APP_PROJECT_DIR}"
        cmake_build "${APP_PROJECT_DIR}"
        ctest --test-dir build/conan/Release --output-on-failure
        ./build/conan/Release/bin/app_project_demo
    )
}

app_deploy_and_run() {
    print_section "app deploy"
    (
        cd "${APP_PROJECT_DIR}"
        ./deploy.sh
        ./deploy/bin/app_project_demo
    )
}
