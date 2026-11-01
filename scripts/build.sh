#!/bin/sh
set -eu
# Locate the source tree independently of the caller's working directory.
root="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
jobs="${1:-4}"
cmake -S "$root" -B "$root/build/linux" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$root/build/linux" --parallel "$jobs"
cmake --install "$root/build/linux" --prefix "$root"
"$root/bin/LSCMM" --capabilities
