#!/usr/bin/env bash
# Prints the jobs the CI (.github/workflows/ci.yml) runs for a change, as
# GitHub Actions step outputs:
#   checks=["scripts",...]  the make check-<target> to run, a JSON array
#   image=true|false        whether to build the image
#   tests=hexa welcome      the components whose image tests run
#                           (make test COMPONENTS=...)
# Reads the changed files' paths, relative to the repository's root, one per
# line, from stdin. A path no rule knows runs everything.
# Usage: git diff --name-only --no-renames main...HEAD | .github/scripts/ci_jobs.sh
#        .github/scripts/ci_jobs.sh --all   (everything)
set -euo pipefail
# shellcheck source=scripts/lib/common.sh
. "$(dirname "$0")/../../scripts/lib/common.sh"

cd "$REPO_ROOT"

components=''
for component_dir in image/src/*/; do
    component=$(basename "$component_dir")
    [[ $component =~ $COMPONENT_NAME_RE ]] || fail "invalid component name: image/src/$component"
    components="${components:+$components }$component"
done

selected_checks=''
selected_tests=''
is_image_selected=false

# Whether the word $1 is in the space-separated list $2.
is_in_list() {
    case " $2 " in
        *" $1 "*) return 0 ;;
        *) return 1 ;;
    esac
}

has_check() { [ -f "scripts/check_${1//-/_}.sh" ]; }

has_tests() { [ -f "image/src/$1/tests/Containerfile" ]; }

select_check() {
    is_in_list "$1" "$selected_checks" || selected_checks="${selected_checks:+$selected_checks }$1"
}

select_tests() {
    is_image_selected=true
    is_in_list "$1" "$selected_tests" || selected_tests="${selected_tests:+$selected_tests }$1"
}

# A component's file: its check, the translations if it has them, and the
# image with its tests (its files go into the image even without tests).
select_component() {
    local component=$1
    if has_check "$component"; then select_check "$component"; fi
    if [ -d "image/src/$component/po" ]; then select_check translations; fi
    is_image_selected=true
    if has_tests "$component"; then select_tests "$component"; fi
}

select_every_test() {
    local component
    is_image_selected=true
    for component in $components; do
        if has_tests "$component"; then select_tests "$component"; fi
    done
}

select_everything() {
    local component
    select_check scripts
    select_check translations
    select_check ci
    for component in $components; do
        select_component "$component"
    done
}

# Selects what a change to the file $1 needs.
select_for_path() {
    local path=$1 component
    if is_shell_script "$path"; then select_check scripts; fi
    case $path in
        scripts/lib/* | scripts/settings/* | Makefile | .github/* | \
            image/build/compile_translations.sh)
            select_everything
            ;;
        scripts/check.sh | .editorconfig) select_check scripts ;;
        scripts/translations.sh) select_check translations ;;
        scripts/check_*.sh)
            component=${path#scripts/check_}
            component=${component%.sh}
            component=${component//_/-}
            if is_in_list "$component" "$components"; then
                select_check "$component"
            else
                select_everything
            fi
            ;;
        image/src/*)
            component=${path#image/src/}
            component=${component%%/*}
            if is_in_list "$component" "$components"; then
                select_component "$component"
            else
                select_everything
            fi
            ;;
        image/* | scripts/image.sh | scripts/test.sh) select_every_test ;;
        # Copied into the image (scripts/image.sh): its build, no tests.
        LICENSE | TRADEMARKS.md) is_image_selected=true ;;
        scripts/publish.sh | dev/* | docs/* | README.md | .gitignore) ;;
        *) select_everything ;;
    esac
}

# Prints the selection, checks and tests in a fixed order: scripts,
# translations, ci, then the components by name.
print_outputs() {
    local target component checks_json='' tests=''
    for target in scripts translations ci $components; do
        if is_in_list "$target" "$selected_checks"; then
            checks_json="${checks_json:+$checks_json,}\"$target\""
        fi
    done
    for component in $components; do
        if is_in_list "$component" "$selected_tests"; then
            tests="${tests:+$tests }$component"
        fi
    done
    printf 'checks=[%s]\n' "$checks_json"
    printf 'image=%s\n' "$is_image_selected"
    printf 'tests=%s\n' "$tests"
}

[ $# -le 1 ] || fail "usage: .github/scripts/ci_jobs.sh [--all] (the changed files' paths on stdin)"
case ${1:-} in
    --all) select_everything ;;
    '')
        while IFS= read -r path || [ -n "$path" ]; do
            [ -n "$path" ] || continue
            select_for_path "$path"
        done
        ;;
    *) fail "usage: .github/scripts/ci_jobs.sh [--all] (the changed files' paths on stdin)" ;;
esac
print_outputs
