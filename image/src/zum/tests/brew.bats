#!/usr/bin/env bats
# brew, the shim sudo zum source install brew enables, and Homebrew's
# profile: nothing here downloads or installs Homebrew. A fake one, in the
# prefix of a linuxbrew made as zum makes it, stands for an installed one.

shim=/usr/libexec/zum/brew
home=/var/opt/linuxbrew
prefix=$home/brew

setup() {
    useradd --system --user-group --home-dir "$home" --no-create-home --shell /usr/sbin/nologin linuxbrew
    install -d -m 0755 -o linuxbrew -g linuxbrew "$home"
}

teardown() {
    rm -rf "$home"
    userdel linuxbrew
}

# What the fake brew prints for read-only commands' environment: its cache
# linuxbrew's, no updates, no install counts.
read_only_environment="1|$home/.cache/Homebrew|999999999|1"

# A fake brew, printing who runs it, where and each argument in brackets,
# then its HOMEBREW_NO_AUTO_UPDATE, HOMEBREW_CACHE,
# HOMEBREW_API_AUTO_UPDATE_SECS, HOMEBREW_NO_ANALYTICS and PATH.
install_fake_homebrew() {
    mkdir -p "$prefix/bin"
    cat >"$prefix/bin/brew" <<'FAKE'
#!/bin/sh
echo "$(id -un) $PWD $(printf '[%s]' "$@")"
echo "${HOMEBREW_NO_AUTO_UPDATE-}|${HOMEBREW_CACHE-}|${HOMEBREW_API_AUTO_UPDATE_SECS-}|${HOMEBREW_NO_ANALYTICS-}|$PATH"
FAKE
    chmod 0755 "$prefix/bin/brew"
    chown -R linuxbrew: "$prefix"
}

@test "brew refuses to run as root" {
    install_fake_homebrew
    run "$shim" --version
    [[ $status -eq 1 && $output == *"Homebrew doesn't run as root"* ]]
}

@test "without Homebrew, brew says how to install it, to everyone" {
    local user
    for user in admin tester; do
        run runuser -u "$user" -- "$shim" install wget
        [[ $status -eq 1 && $output == *"An administrator can install it with: sudo zum source install brew"* ]] || {
            echo "$user: $output"
            return 1
        }
    done
    [[ ! -e $prefix ]]
}

@test "without Homebrew installed, there's no brew in PATH" {
    run runuser -u tester -- bash -lc 'command -v brew'
    [[ $status -ne 0 ]]
}

@test "only administrators change Homebrew" {
    local arguments
    install_fake_homebrew
    for arguments in install upgrade uninstall "--verbose search"; do
        # shellcheck disable=SC2086 # the words of the command
        run runuser -u tester -- "$shim" $arguments wget
        [[ $status -eq 1 && $output == *"only administrators (group wheel)"* ]] || {
            echo "$arguments: $output"
            return 1
        }
    done
}

@test "everyone runs the read-only commands, as themselves, from linuxbrew's cache, downloading nothing" {
    local user command
    install_fake_homebrew
    for user in admin tester; do
        for command in help --help -h search -S info abv desc list ls deps uses --version; do
            run bash -c "cd / && runuser -u $user -- $shim $command 'a b' c"
            [[ $status -eq 0 && ${lines[0]} == "$user / [$command][a b][c]" && ${lines[1]} == "$read_only_environment|"* ]] || {
                echo "$user $command: $output"
                return 1
            }
        done
    done
}

@test "everyone sees the help of brew without arguments, as themselves" {
    local user
    install_fake_homebrew
    for user in admin tester; do
        run bash -c "cd / && runuser -u $user -- $shim"
        [[ $status -eq 0 && ${lines[0]} == "$user / []" && ${lines[1]} == "$read_only_environment|"* ]] || {
            echo "$user: $output"
            return 1
        }
    done
}

@test "administrators run the rest as linuxbrew, with Homebrew's bin last in PATH" {
    install_fake_homebrew
    run bash -c "cd / && runuser -u admin -- $shim install 'a b' c"
    [[ $status -eq 0 && ${lines[0]} == "linuxbrew / [install][a b][c]" && ${lines[1]} == "||||/usr/bin:/usr/sbin:$prefix/bin" ]]
}

@test "after brew update, administrators' brew loads the catalog as linuxbrew, for everyone's searches" {
    local command
    install_fake_homebrew
    # What the fake runs, where its output can't show.
    echo 'echo "$(id -un) $(printf "[%s]" "$@") ${HOMEBREW_NO_AUTO_UPDATE-}" >>'"$home/calls" >>"$prefix/bin/brew"
    for command in update up; do
        rm -f "$home/calls"
        run bash -c "cd / && runuser -u admin -- $shim $command"
        [[ $status -eq 0 && ${lines[0]} == "linuxbrew / [$command]" ]] || {
            echo "$command: $output"
            return 1
        }
        [[ $(<"$home/calls") == "linuxbrew [$command] "$'\n'"linuxbrew [search][--formula][git] 1" ]] || {
            echo "$command: $(<"$home/calls")"
            return 1
        }
    done
}

@test "from a folder linuxbrew can't read, brew runs from linuxbrew's home" {
    install_fake_homebrew
    chmod 0700 /home/admin
    run bash -c "cd /home/admin && runuser -u admin -- $shim install x"
    [[ $status -eq 0 && ${lines[0]} == "linuxbrew $home "* ]]
}

@test "the profile puts Homebrew after the system's commands, once, and no completion" {
    local user
    install_fake_homebrew
    for user in admin tester; do
        run runuser -u "$user" -- bash -c '. /etc/profile.d/homebrew.sh; . /etc/profile.d/homebrew.sh; echo "$PATH"; complete -p brew'
        [[ ${lines[0]} == *":$prefix/bin:$prefix/sbin" && ${lines[0]} != *"$prefix/bin"*"$prefix/bin"* ]] || {
            echo "$user: $output"
            return 1
        }
        [[ $output == *"no completion specification"* ]]
    done
}

@test "the profile changes nothing for root, nor without Homebrew" {
    install_fake_homebrew
    run bash -c 'before=$PATH; . /etc/profile.d/homebrew.sh; [ "$PATH" = "$before" ]'
    [[ $status -eq 0 ]]
    rm -rf "$prefix"
    run runuser -u tester -- sh -c 'before=$PATH; . /etc/profile.d/homebrew.sh; [ "$PATH" = "$before" ]'
    [[ $status -eq 0 ]]
}

@test "brew's messages are in the user's language" {
    run env LANG=es_ES.UTF-8 runuser -u tester -- "$shim" install wget
    [[ $output == *"Homebrew no está instalado"* ]]
}

@test "the shim, its profile and the git its installer needs are there; Homebrew on demand isn't" {
    [[ -x $shim && -f /etc/profile.d/homebrew.sh ]]
    command -v git
    local gone
    for gone in /usr/bin/brew /usr/libexec/bresca/homebrew \
        /usr/lib/systemd/system/accounts-daemon.service.d/50-brescaos-homebrew.conf \
        /usr/lib/tmpfiles.d/homebrew.conf /usr/share/locale/es/LC_MESSAGES/homebrew.mo; do
        [[ ! -e $gone ]] || {
            echo "still there: $gone"
            return 1
        }
    done
    ! grep -q '^USERDEL_CMD' /etc/login.defs
}
