#!/usr/bin/env bats
# zum is where image/Containerfile installs it.

@test "zum is there and prints its version" {
    run zum --version
    [[ $status -eq 0 ]]
    [[ $output =~ ^zum\ [0-9]+\.[0-9]+\.[0-9]+$ ]] || {
        echo "unexpected: $output"
        return 1
    }
}

@test "the help is in the user's language, English by default" {
    run env LANG=es_ES.UTF-8 zum --help
    [[ $status -eq 0 && $output == *"El gestor de software de BrescaOS."* ]]
    run env LANG=ca_ES.UTF-8 zum --help
    [[ $status -eq 0 && $output == *"El gestor de programari de BrescaOS."* ]]
    run env LANG=C.UTF-8 zum --help
    [[ $status -eq 0 && $output == *"BrescaOS's software manager."* ]]
}

@test "the help's own words come translated from Qt" {
    run env LANG=es_ES.UTF-8 zum --help
    [[ $status -eq 0 && $output != *"Usage:"* && $output != *"Options:"* ]] || {
        echo "Qt's strings aren't translated: $output"
        return 1
    }
}

@test "installing a source needs root, and says so in the user's language" {
    # nobody: the tests run as root.
    run setpriv --reuid=nobody --regid=nobody --clear-groups env LANG=es_ES.UTF-8 zum source install brew
    [[ $status -eq 1 && $output == "zum: ejecútalo con sudo: sudo zum source install brew" ]] || {
        echo "unexpected ($status): $output"
        return 1
    }
}

# The words bash offers for the command line $1, completed at its end.
completions() {
    # shellcheck disable=SC1091 # the image's files
    source /usr/share/bash-completion/bash_completion
    # shellcheck disable=SC1091
    source /usr/share/bash-completion/completions/zum
    # shellcheck disable=SC2206 # the words of $1, split as bash would
    COMP_WORDS=($1)
    [[ $1 != *' ' ]] || COMP_WORDS+=('')
    COMP_CWORD=$((${#COMP_WORDS[@]} - 1))
    COMP_LINE=$1 COMP_POINT=${#1}
    _comp_cmd_zum zum "${COMP_WORDS[COMP_CWORD]}" "${COMP_WORDS[COMP_CWORD - 1]}"
    echo "${COMPREPLY[*]}"
}

@test "bash completes every level's commands, sources and options" {
    [[ $(completions 'zum ') == 'source --help --version' ]]
    [[ $(completions 'zum s') == 'source' ]]
    [[ $(completions 'zum source ') == 'install --help' ]]
    [[ $(completions 'zum source install ') == 'brew --help' ]]
    [[ $(completions 'zum source install brew ') == '' ]]
}

@test "Homebrew's folder is mounted without setuid once it's there" {
    local unit=/usr/lib/systemd/system/var-opt-linuxbrew.mount
    grep -qx 'Options=bind,nosuid,nodev' "$unit"
    grep -qx 'ConditionPathIsDirectory=/var/opt/linuxbrew' "$unit"
    [[ -e /etc/systemd/system/local-fs.target.wants/var-opt-linuxbrew.mount ]]
}
