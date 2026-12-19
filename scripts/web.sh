#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
exec uv run Source/vendor/pulso/common/tools/web/build.py . --product Semilla "$@"
