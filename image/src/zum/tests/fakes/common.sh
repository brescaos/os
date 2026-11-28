# shellcheck shell=bash
# What every fake shares. The tests (commandtest, installtest) copy the fakes
# into a folder of their own, where they keep their state: they get no
# environment from zum.
# shellcheck disable=SC2034 # the fakes use it
fakes=$(dirname "${BASH_SOURCE[0]}")

# Adds the call to calls.log: its name, then each argument in brackets.
record() {
    {
        printf '%s' "${0##*/}"
        printf '[%s]' "$@"
        echo
    } >>"$fakes/calls.log"
}

# Whether the test makes $1 fail (a file fail-$1).
is_failing() {
    [[ -e $fakes/fail-$1 ]]
}
