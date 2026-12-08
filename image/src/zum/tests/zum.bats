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

@test "installing, removing or updating needs root, and says so in the user's language" {
    local command
    for command in "source install brew" "source uninstall brew" "update"; do
        # nobody: the tests run as root.
        # shellcheck disable=SC2086 # the command's words
        run setpriv --reuid=nobody --regid=nobody --clear-groups env LANG=es_ES.UTF-8 zum $command
        [[ $status -eq 1 && $output == "zum: ejecútalo con sudo: sudo zum $command" ]] || {
            echo "unexpected ($status): $output"
            return 1
        }
    done
}

@test "searching and showing a package refuse root, in the user's language" {
    local command
    for command in search info; do
        run env LANG=es_ES.UTF-8 zum "$command" node
        [[ $status -eq 1 && $output == "zum: zum $command no necesita sudo: ejecútalo como tu usuario." ]] || {
            echo "unexpected ($status): $output"
            return 1
        }
    done
}

@test "installing and removing refuse root without sudo, in the user's language" {
    local command
    for command in install uninstall; do
        run env -u SUDO_UID LANG=es_ES.UTF-8 zum "$command" node
        [[ $status -eq 1 && $output == "zum: ejecútalo como tu usuario, con o sin sudo." ]] || {
            echo "unexpected ($status): $output"
            return 1
        }
    done
}

@test "a disabled source is neither searched nor updated, and enabling it again brings it back" {
    run zum source disable flatpak
    [[ $status -eq 0 && $output == "Flatpak disabled." ]]
    [[ $(stat -c %a /etc/zum/zum.conf) == 644 ]]
    # nobody: the tests run as root. Without Homebrew, nothing's left.
    run setpriv --reuid=nobody --regid=nobody --clear-groups env HOME=/ zum search firefox
    [[ $status -eq 1 && $output == "zum: every source is disabled. An administrator can enable one with: sudo zum source enable <source>" ]] || {
        echo "unexpected ($status): $output"
        return 1
    }
    run setpriv --reuid=nobody --regid=nobody --clear-groups env HOME=/ zum info --flatpak firefox
    [[ $status -eq 1 && $output == "zum: Flatpak is disabled. An administrator can enable it with: sudo zum source enable flatpak" ]]
    run zum update
    [[ $status -eq 0 && $output == "Every source is disabled: nothing to update." ]]
    run zum source enable flatpak
    [[ $status -eq 0 && $output == "Flatpak enabled." ]]
    rm -rf /etc/zum
}

@test "Homebrew is enabled or disabled only once it's installed" {
    run zum source enable brew
    [[ $status -eq 1 && $output == *"Homebrew isn't installed."* ]]
    [[ ! -e /etc/zum ]]
}

@test "zum update waits for another zum before looking at its sources" {
    # Another zum's lock, held by the test until zum says it waits for it.
    exec {lock}>/run/zum.lock
    flock "$lock"
    zum update --brew >"$BATS_TEST_TMPDIR/output" 2>&1 {lock}>&- &
    local zum_pid=$!
    for _ in {1..200}; do
        grep -qF "Waiting for another zum to finish…" "$BATS_TEST_TMPDIR/output" && break
        sleep 0.05
    done
    exec {lock}>&-
    local zum_status=0
    wait "$zum_pid" || zum_status=$?
    output=$(<"$BATS_TEST_TMPDIR/output")
    [[ $zum_status -eq 1 && $output == "Waiting for another zum to finish…"$'\n'"zum: Homebrew isn't installed. An administrator can install it with: sudo zum source install brew" ]] || {
        echo "unexpected ($zum_status): $output"
        return 1
    }
}

@test "removing Homebrew asks first, and needs a terminal for it" {
    run zum source uninstall brew </dev/null
    [[ $status -eq 1 && $output == "zum: there's no terminal to ask on: run it with --yes to remove Homebrew without asking." ]] || {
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
    [[ $(completions 'zum ') == 'info install search source uninstall update --help --version' ]]
    [[ $(completions 'zum install ') == '--brew --flatpak --yes --format= --help' ]]
    [[ $(completions 'zum install --format=') == 'json text' ]]
    [[ $(completions 'zum install --format=j') == 'json' ]]
    [[ $(completions 'zum install --format ') == 'json text' ]]
    [[ $(completions 'zum uninstall ') == '--brew --flatpak --yes --format= --help' ]]
    [[ $(completions 'zum uninstall --format=') == 'json text' ]]
    [[ $(completions 'zum uninstall --format ') == 'json text' ]]
    [[ $(completions 'zum info ') == '--brew --flatpak --help' ]]
    [[ $(completions 'zum so') == 'source' ]]
    [[ $(completions 'zum search ') == '--help' ]]
    [[ $(completions 'zum search node ') == '' ]]
    [[ $(completions 'zum source ') == 'install uninstall enable disable --help' ]]
    [[ $(completions 'zum source enable ') == 'brew flatpak --help' ]]
    [[ $(completions 'zum source disable ') == 'brew flatpak --help' ]]
    [[ $(completions 'zum source install ') == 'brew --help' ]]
    [[ $(completions 'zum source install brew ') == '' ]]
    [[ $(completions 'zum source uninstall ') == 'brew --yes --help' ]]
    [[ $(completions 'zum update ') == '--brew --flatpak --help' ]]
    [[ $(completions 'zum update --brew ') == '--brew --flatpak --help' ]]
}

@test "Homebrew's folder is mounted without setuid once it's there" {
    local unit=/usr/lib/systemd/system/var-opt-linuxbrew.mount
    grep -qx 'Options=bind,nosuid,nodev' "$unit"
    grep -qx 'ConditionPathIsDirectory=/var/opt/linuxbrew' "$unit"
    [[ -e /etc/systemd/system/local-fs.target.wants/var-opt-linuxbrew.mount ]]
}

@test "zum's timer updates the catalogs a minute after boot and every 6 hours" {
    local folder=/usr/lib/systemd/system
    grep -qx 'ExecStart=/usr/bin/zum update' "$folder/zum-update.service"
    grep -qx 'OnBootSec=1min' "$folder/zum-update.timer"
    grep -qx 'OnUnitActiveSec=6h' "$folder/zum-update.timer"
    run systemd-analyze verify "$folder/zum-update.service" "$folder/zum-update.timer"
    [[ $status -eq 0 ]] || {
        echo "systemd-analyze: $output"
        return 1
    }
    [[ -e /etc/systemd/system/timers.target.wants/zum-update.timer ]]
}
