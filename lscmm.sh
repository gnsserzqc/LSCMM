#!/bin/sh
set -eu
root="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
export PYTHONPATH="$root/python"
exec "${LSCMM_PYTHON:-python3}" -m lscmm "$@"
