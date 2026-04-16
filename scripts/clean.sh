#!/usr/bin/env bash
set -euo pipefail

BASEKIT_DIR="${BASEKIT_DIR:-/workspace/basekit}"
APP_PROJECT_DIR="${APP_PROJECT_DIR:-/workspace/app_project}"

paths=(
    "${BASEKIT_DIR}/build"
    "${BASEKIT_DIR}/CMakeUserPresets.json"
    "${BASEKIT_DIR}/test_package/build"
    "${BASEKIT_DIR}/test_package/CMakePresets.json"
    "${BASEKIT_DIR}/test_package/CMakeUserPresets.json"
)

if [[ -d "${APP_PROJECT_DIR}" ]]; then
    paths+=(
        "${APP_PROJECT_DIR}/build"
        "${APP_PROJECT_DIR}/deploy"
        "${APP_PROJECT_DIR}/CMakeUserPresets.json"
    )
fi

echo "Cleaning generated workspace artifacts"
echo "This script does not touch the Conan cache at ~/.conan2"

for path in "${paths[@]}"; do
    if [[ -e "${path}" ]]; then
        echo "remove ${path}"
        rm -rf "${path}"
    fi
done

echo "Workspace clean complete"
