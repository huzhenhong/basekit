#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

"${SCRIPT_DIR}/basekit_create.sh"
"${SCRIPT_DIR}/app_packaged.sh"
"${SCRIPT_DIR}/app_editable.sh"
"${SCRIPT_DIR}/app_deploy.sh"
