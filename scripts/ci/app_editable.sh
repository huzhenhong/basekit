#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=/workspace/basekit/scripts/ci/common.sh
source "${SCRIPT_DIR}/common.sh"

require_dir "${BASEKIT_DIR}"
require_dir "${APP_PROJECT_DIR}"
ensure_conan

basekit_editable_add
basekit_editable_prepare
app_install_build_test
