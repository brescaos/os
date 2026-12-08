#!/usr/bin/env bash
# Compiles zum (image/src/zum/) with its tests into build/zum/ and runs them
# (make check-zum).
set -euo pipefail
. "$(dirname "$0")/lib/common.sh"

require_cmd cmake "Install the build dependencies in image/src/zum/README.md to run make check-zum."

build_dir=$REPO_ROOT/build/zum
cpu_count=$(getconf _NPROCESSORS_ONLN)

cmake -S "$REPO_ROOT/image/src/zum" -B "$build_dir/build" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON >/dev/null
cmake --build "$build_dir/build" --parallel "$cpu_count"
ctest --test-dir "$build_dir/build" --output-on-failure --parallel "$cpu_count"
ok "zum: compiled and tested"
