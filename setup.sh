#!/bin/sh
set -eu
jobs=4
while [ "$#" -gt 0 ]; do
  case "$1" in
    --help|-h)
      printf '%s\n' 'Usage: sh setup.sh [--jobs NUMBER]' \
        '--jobs, -j NUMBER  Maximum parallel C++ build tasks. Default: 4.' \
        '--help, -h        Show help without installing or building.' \
        'Example: sh setup.sh --jobs 4' \
        'Uses existing Python 3.10+. Optional interpreter: LSCMM_PYTHON.'
      exit 0 ;;
    --jobs|-j)
      [ "$#" -ge 2 ] || { echo 'Missing --jobs value' >&2; exit 2; }
      jobs=$2; shift 2 ;;
    [0-9]*)
      jobs=$1; shift ;; # Previous positional syntax.
    *) echo 'Unknown option. Use sh setup.sh --help.' >&2; exit 2 ;;
  esac
done
case "$jobs" in ''|*[!0-9]*|0|0*) echo 'jobs must be a positive integer' >&2; exit 2 ;; esac
printf 'Parallel build jobs: %s\n' "$jobs"
root="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
python="${LSCMM_PYTHON:-python3}"
"$python" -c 'import sys; assert sys.version_info >= (3,10), "Python 3.10 or newer is required"'
for tool in cmake ninja c++; do
  command -v "$tool" >/dev/null 2>&1 || { echo "Missing build tool: $tool" >&2; exit 1; }
done
# Do not use sudo, create a venv, or bypass externally-managed protections.
if ! "$python" -m pip install -e "$root/python"; then
  echo 'Dependency installation failed. Select a writable Python with LSCMM_PYTHON.' >&2
  exit 1
fi
sh "$root/scripts/build.sh" "$jobs"
sh "$root/lscmm.sh" --help
