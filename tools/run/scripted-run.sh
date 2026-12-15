#!/usr/bin/env bash
# Deprecated wrapper; use: python3 tools/scripting/scripted_run.py [name]
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
exec python3 "$root/tools/scripting/scripted_run.py" "$@"
