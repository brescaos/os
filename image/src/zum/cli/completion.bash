# shellcheck shell=bash
# Bash completion for zum. Keep the commands, sources and options in sync
# with each level's parser (main.cpp, info/info.cpp, install/install.cpp,
# search/search.cpp, source/source.cpp, source/install/install.cpp,
# source/uninstall/uninstall.cpp, source/enable/enable.cpp,
# source/disable/disable.cpp, uninstall/uninstall.cpp, update/update.cpp).
# bash-completion loads this file the first time "zum" is completed.

_comp_cmd_zum() {
    # shellcheck disable=SC2034 # prev and comp_args are set for _comp_initialize
    local cur prev words cword comp_args
    _comp_initialize -- "$@" || return

    if ((cword == 1)); then
        _comp_compgen -- -W 'info install search source uninstall update --help --version'
    elif [[ ${words[1]} == info ]] && ((cword >= 2)); then
        _comp_compgen -- -W '--brew --flatpak --help'
    elif [[ ${words[1]} == install || ${words[1]} == uninstall ]] && ((cword >= 2)); then
        _comp_compgen -- -W '--brew --flatpak --yes --help'
    elif [[ ${words[1]} == search ]] && ((cword == 2)); then
        _comp_compgen -- -W '--help'
    elif [[ ${words[1]} == update ]] && ((cword >= 2)); then
        _comp_compgen -- -W '--brew --flatpak --help'
    elif [[ ${words[1]} == source ]] && ((cword == 2)); then
        _comp_compgen -- -W 'install uninstall enable disable --help'
    elif [[ ${words[1]} == source && ${words[2]} == install ]] && ((cword == 3)); then
        _comp_compgen -- -W 'brew --help'
    elif [[ ${words[1]} == source && (${words[2]} == enable || ${words[2]} == disable) ]] && ((cword == 3)); then
        _comp_compgen -- -W 'brew flatpak --help'
    elif [[ ${words[1]} == source && ${words[2]} == uninstall ]] && ((cword >= 3)); then
        _comp_compgen -- -W 'brew --yes --help'
    fi
} \
    && complete -F _comp_cmd_zum zum
