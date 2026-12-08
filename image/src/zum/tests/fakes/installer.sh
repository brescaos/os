#!/usr/bin/env bash
# Fake Homebrew installer, which the fake curl writes: installs the fake brew
# in --path=<prefix>. With a file slow-installer, it takes that many seconds.
set -euo pipefail
# shellcheck source=SCRIPTDIR/common.sh
. "@FAKES@/common.sh"
record "$@"
is_failing installer && exit 1
[[ ! -e $fakes/slow-installer ]] || exec sleep "$(<"$fakes/slow-installer")"
prefix=${1#--path=}
mkdir -p "$prefix/bin"
# Split, or the fake curl would replace it too.
sed "s|@""FAKES@|$fakes|" "$fakes/brew" >"$prefix/bin/brew"
chmod +x "$prefix/bin/brew"
