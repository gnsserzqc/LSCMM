#!/bin/sh
set -eu
root="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
if [ "$#" -lt 1 ]; then
  echo 'Usage: sh analyze.sh RUN_DIRECTORY [analysis options]' >&2
  exit 2
fi
input=$1
shift
sh "$root/lscmm.sh" analyze --input "$input" "$@"
