#!/usr/bin/env bash
set -euo pipefail

BASEKIT_DIR="${BASEKIT_DIR:-/workspace/basekit}"
CONAN_BIN="${CONAN_BIN:-/root/.local/bin/conan}"
CPPSTD="${CPPSTD:-17}"
BUILD_EXAMPLES="${BUILD_EXAMPLES:-ON}"
BUILD_TESTS="${BUILD_TESTS:-ON}"
BUILD_BENCHMARKS="${BUILD_BENCHMARKS:-ON}"

usage() {
    cat <<'EOF'
Usage:
  ./scripts/dev_build.sh [release|debug|both]

Default:
  release

Environment overrides:
  BASEKIT_DIR
  CONAN_BIN
  CPPSTD
  BUILD_EXAMPLES=ON|OFF
  BUILD_TESTS=ON|OFF
  BUILD_BENCHMARKS=ON|OFF
EOF
}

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

normalize_build_type() {
    local value="$1"
    case "${value}" in
        release | Release)
            printf 'Release'
            ;;
        debug | Debug)
            printf 'Debug'
            ;;
        *)
            echo "unsupported build type: ${value}" >&2
            usage >&2
            exit 1
            ;;
    esac
}

conan_install() {
    local build_type="$1"

    print_section "conan install ${build_type}"
    (
        cd "${BASEKIT_DIR}"
        "${CONAN_BIN}" install . \
            -of build \
            -s "compiler.cppstd=${CPPSTD}" \
            -s "build_type=${build_type}" \
            --build=missing
    )
}

cmake_configure() {
    local build_type="$1"
    local build_dir="${BASEKIT_DIR}/build/conan/${build_type}"

    print_section "cmake configure ${build_type}"
    cmake \
        -S "${BASEKIT_DIR}" \
        -B "${build_dir}" \
        -DCMAKE_TOOLCHAIN_FILE="${build_dir}/generators/conan_toolchain.cmake" \
        -DCMAKE_POLICY_DEFAULT_CMP0091=NEW \
        -DCMAKE_BUILD_TYPE="${build_type}" \
        -DBASEKIT_BUILD_EXAMPLES="${BUILD_EXAMPLES}" \
        -DBASEKIT_BUILD_TESTS="${BUILD_TESTS}" \
        -DBASEKIT_BUILD_BENCHMARKS="${BUILD_BENCHMARKS}"
}

cmake_build() {
    local build_type="$1"

    print_section "cmake build ${build_type}"
    cmake --build "${BASEKIT_DIR}/build/conan/${build_type}"
}

sync_compile_commands() {
    local build_type="$1"
    local source_db="${BASEKIT_DIR}/build/conan/${build_type}/compile_commands.json"
    local target_db="${BASEKIT_DIR}/build/compile_commands.json"

    if [[ ! -f "${source_db}" ]]; then
        echo "compile_commands.json not found: ${source_db}" >&2
        exit 1
    fi

    print_section "sync compile_commands ${build_type}"
    cp "${source_db}" "${target_db}"
}

cmake_test() {
    local build_type="$1"

    if [[ "${BUILD_TESTS}" != "ON" ]]; then
        return
    fi

    print_section "ctest ${build_type}"
    ctest --test-dir "${BASEKIT_DIR}/build/conan/${build_type}" --output-on-failure
}

build_one() {
    local build_type="$1"
    conan_install "${build_type}"
    cmake_configure "${build_type}"
    cmake_build "${build_type}"
    sync_compile_commands "${build_type}"
    cmake_test "${build_type}"
}

main() {
    local mode="${1:-release}"

    if [[ "${mode}" == "-h" || "${mode}" == "--help" ]]; then
        usage
        exit 0
    fi

    require_dir "${BASEKIT_DIR}"
    require_file "${CONAN_BIN}"

    case "${mode}" in
        release | Release | debug | Debug)
            build_one "$(normalize_build_type "${mode}")"
            ;;
        both)
            build_one Release
            build_one Debug
            ;;
        *)
            echo "unsupported mode: ${mode}" >&2
            usage >&2
            exit 1
            ;;
    esac
}

main "$@"
