#!/usr/bin/env bash
# Compiles autotiling (image/src/autotile/) with its tests into build/autotile/
# and runs them, offscreen (make check-autotile). Its KCM compiles in its
# translated metadata, so the translations are compiled first, as the image's
# translations stage does. Then it fails unless the tests ran every line of
# the C++ in its src/ (gcov, from the counts its --coverage build writes).
set -euo pipefail
. "$(dirname "$0")/lib/common.sh"

require_cmd cmake "Install the build dependencies in image/src/autotile/README.md to run make check-autotile."
require_cmd gcov "Install gcc to run make check-autotile (image/src/autotile/README.md)."
require_cmd jq "Install jq to run make check-autotile (image/src/autotile/README.md)."
require_cmd dbus-run-session "Install dbus-daemon to run make check-autotile (image/src/autotile/README.md)."

component_dir=$REPO_ROOT/image/src/autotile
build_dir=$REPO_ROOT/build/autotile
cpu_count=$(getconf _NPROCESSORS_ONLN)

# Fails unless gcov shows every line of the C++ in the folder $1 run by the
# tests, from the counts they just wrote. A line counts as run when any code
# on it ran: kcm.cpp's K_PLUGIN_CLASS_WITH_JSON line also holds its plugin
# factory's destructors, which no process calls. A .cpp no test ran (it has
# no counts at all) is listed too.
check_coverage() {
    local src_dir=$1 file uncovered
    local cpp_files=()
    while IFS= read -r file; do
        cpp_files+=("$file")
    done < <(find "$src_dir" -name '*.cpp')
    uncovered=$(cd "$build_dir/build" \
        && find . -name '*.gcda' -exec gcov --json-format --stdout {} + \
        | jq -nr --arg src "$src_dir/" '
            [inputs | .files[] | select(.file | startswith($src)) | .file as $file
             | .lines[] | {$file, line: .line_number, count}]
            | group_by(.file)
            | (map(.[0].file) as $measured
               | $ARGS.positional[] | select(IN($measured[]) | not)
               | "\(ltrimstr($src)): no test runs it"),
              (.[] | .[0].file as $file
               | [group_by(.line)[] | select(all(.count == 0)) | .[0].line]
               | select(length > 0)
               | "\($file | ltrimstr($src)): lines \(map(tostring) | join(", ")) not run")
        ' --args "${cpp_files[@]}")
    if [ -n "$uncovered" ]; then
        printf '%s\n' "$uncovered" >&2
        fail "autotile: the tests don't run every line of the C++ in src/ (gcov)"
    fi
}

rm -rf "$build_dir/translations" "$build_dir/metadata"
bash "$REPO_ROOT/image/build/compile_translations.sh" "$REPO_ROOT/image/src" \
    "$build_dir/translations" "$build_dir/metadata"
# Debug: unoptimized, so the lines gcov counts are the source's.
cmake -S "$component_dir" -B "$build_dir/build" -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON \
    -DTRANSLATED_METADATA_DIR="$build_dir/metadata/autotile" >/dev/null
cmake --build "$build_dir/build" --parallel "$cpu_count"
# Counts from an earlier run would add to this one's.
find "$build_dir/build" -name '*.gcda' -delete
ctest --test-dir "$build_dir/build" --output-on-failure --parallel "$cpu_count"
check_coverage "$component_dir/src"
ok "autotile: compiled and tested, every line of its C++ run"
