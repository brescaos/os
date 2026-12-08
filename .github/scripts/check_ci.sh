#!/usr/bin/env bash
# Tests .github/scripts/ci_jobs.sh, which picks the CI's jobs for a
# change (make check-ci): each case gives it changed paths and compares what
# it prints. It runs on a fixture tree of its own, so the cases don't depend
# on this repository's components.
set -euo pipefail
# shellcheck source=scripts/lib/common.sh
. "$(dirname "$0")/../../scripts/lib/common.sh"

fixture=$(mktemp -d)
trap 'rm -rf "$fixture"' EXIT

# Writes an empty file at each path given, in the fixture.
add_files() {
    local path
    for path in "$@"; do
        mkdir -p "$fixture/$(dirname "$path")"
        : >"$fixture/$path"
    done
}

# Writes a bash script (its shebang only) at each path given, in the fixture.
add_shell_scripts() {
    local path
    for path in "$@"; do
        mkdir -p "$fixture/$(dirname "$path")"
        printf '#!/usr/bin/env bash\n' >"$fixture/$path"
    done
}

# The script under test and what it sources.
mkdir -p "$fixture/.github/scripts" "$fixture/scripts/lib" "$fixture/scripts/settings"
cp "$REPO_ROOT/.github/scripts/ci_jobs.sh" "$fixture/.github/scripts/"
cp "$REPO_ROOT/scripts/lib/common.sh" "$fixture/scripts/lib/"
cp "$REPO_ROOT/scripts/settings/settings.sh" "$fixture/scripts/settings/"
# Three components: full-one has a check, translations and image tests,
# tested only image tests, bare none of them.
add_files image/src/full-one/main.cpp image/src/full-one/po/es.po \
    image/src/full-one/tests/Containerfile image/src/full-one/tests/install.bats \
    image/src/tested/main.cpp image/src/tested/tests/Containerfile \
    image/src/bare/main.cpp dev/notes.txt
add_shell_scripts image/src/full-one/run scripts/check_full_one.sh \
    scripts/check.sh scripts/translations.sh \
    scripts/image.sh scripts/test.sh scripts/publish.sh \
    image/build/system.sh dev/tool.sh

failed_cases=0

# Prints what ci_jobs.sh prints for the selection checks=[$1], image=$2,
# tests=$3.
outputs() {
    printf 'checks=[%s]\nimage=%s\ntests=%s\n' "$1" "$2" "$3"
}

# Prints what ci_jobs.sh picks, in the fixture, for the changed paths given
# as arguments.
jobs_for() {
    printf '%s\n' "$@" | bash "$fixture/.github/scripts/ci_jobs.sh"
}

# Counts the case $1 as failed unless what ci_jobs.sh printed ($3) is what
# the case expects ($2).
expect() {
    local case_name=$1 expected=$2 actual=$3
    [ "$actual" != "$expected" ] || return 0
    warn "$case_name: expected"$'\n'"$expected"$'\n'"got"$'\n'"$actual"
    failed_cases=$((failed_cases + 1))
}

every_test='full-one tested'
everything=$(outputs '"scripts","translations","ci","full-one"' true "$every_test")
nothing=$(outputs '' false '')

expect "no changes" "$nothing" "$(jobs_for '')"
expect "docs" "$nothing" "$(jobs_for docs/building.md README.md .gitignore)"
expect "the license" "$(outputs '' true '')" "$(jobs_for LICENSE TRADEMARKS.md)"
expect "a component's file" "$(outputs '"translations","full-one"' true full-one)" \
    "$(jobs_for image/src/full-one/main.cpp)"
expect "a component's shell script" "$(outputs '"scripts","translations","full-one"' true full-one)" \
    "$(jobs_for image/src/full-one/run)"
expect "a component's bats test" "$(outputs '"scripts","translations","full-one"' true full-one)" \
    "$(jobs_for image/src/full-one/tests/install.bats)"
expect "a component with only image tests" "$(outputs '' true tested)" \
    "$(jobs_for image/src/tested/main.cpp)"
expect "a component with nothing to check or test" "$(outputs '' true '')" \
    "$(jobs_for image/src/bare/main.cpp)"
expect "two components' files" "$(outputs '"translations","full-one"' true "$every_test")" \
    "$(jobs_for image/src/tested/main.cpp image/src/full-one/main.cpp)"
expect "a component's check script" "$(outputs '"scripts","full-one"' false '')" \
    "$(jobs_for scripts/check_full_one.sh)"
expect "the image" "$(outputs '' true "$every_test")" \
    "$(jobs_for image/Containerfile image/assets/logo.svg)"
expect "an image build script" "$(outputs '"scripts"' true "$every_test")" \
    "$(jobs_for image/build/system.sh)"
expect "the image's scripts" "$(outputs '"scripts"' true "$every_test")" \
    "$(jobs_for scripts/image.sh scripts/test.sh)"
expect "the translations' script" "$(outputs '"scripts","translations"' false '')" \
    "$(jobs_for scripts/translations.sh)"
expect "the shell checks" "$(outputs '"scripts"' false '')" \
    "$(jobs_for scripts/check.sh .editorconfig)"
expect "the publishing script" "$(outputs '"scripts"' false '')" "$(jobs_for scripts/publish.sh)"
expect "a development script" "$(outputs '"scripts"' false '')" "$(jobs_for dev/tool.sh)"
expect "other development files" "$nothing" "$(jobs_for dev/notes.txt dev/deleted.sh)"
for path in Makefile .github/workflows/ci.yml .github/scripts/ci_jobs.sh .github/scripts/check_ci.sh scripts/lib/common.sh \
    scripts/settings/settings.sh image/build/compile_translations.sh \
    image/src/gone/main.cpp scripts/check_gone.sh unknown/file; do
    expect "$path" "$everything" "$(jobs_for "$path")"
done
expect "--all" "$everything" "$(bash "$fixture/.github/scripts/ci_jobs.sh" --all </dev/null)"
if bash "$fixture/.github/scripts/ci_jobs.sh" --unknown </dev/null >/dev/null 2>&1; then
    warn "an unknown option: expected ci_jobs.sh to fail"
    failed_cases=$((failed_cases + 1))
fi
if bash "$fixture/.github/scripts/ci_jobs.sh" --all --all </dev/null >/dev/null 2>&1; then
    warn "two arguments: expected ci_jobs.sh to fail"
    failed_cases=$((failed_cases + 1))
fi

[ "$failed_cases" -eq 0 ] || fail ".github/scripts/ci_jobs.sh: $failed_cases cases failed"
ok "ci jobs: every case as expected"
