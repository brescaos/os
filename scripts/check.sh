#!/usr/bin/env bash
# Checks (make check): shellcheck, shfmt and bash syntax on every shell script and bats test.
set -euo pipefail
. "$(dirname "$0")/lib/common.sh"

for tool in shellcheck shfmt; do
    command -v "$tool" >/dev/null 2>&1 \
        || fail "$tool not found: install it to run make check"
done

cd "$REPO_ROOT"

# Every shell script in the repository: *.sh, *.bats, or a bash/sh shebang.
files=$(
    find . -path ./.git -prune -o -type f -print \
        | sort \
        | while IFS= read -r f; do
            # if, not &&: a non-script as the last file must not fail the pipeline
            if is_shell_script "$f"; then
                printf '%s\n' "${f#./}"
            fi
        done
)
[ -n "$files" ] || fail "no shell scripts found"

status=0
for f in $files; do
    # bats' @test isn't bash: shellcheck and shfmt parse the bats tests.
    case $f in
        *.bats) continue ;;
    esac
    bash -n "$f" || status=1
done
# shellcheck disable=SC2086 # word splitting over the file list is intended
shellcheck -x -S warning -s bash $files || status=1
# shellcheck disable=SC2086 # word splitting over the file list is intended
shfmt -d $files || status=1

[ "$status" -eq 0 ] || fail "checks failed"
ok "shellcheck, shfmt and syntax clean"
