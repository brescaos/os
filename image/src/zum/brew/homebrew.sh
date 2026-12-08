# shellcheck shell=sh
# Homebrew, once an administrator installed it (sudo zum source install brew):
# what it installs goes in every user's PATH after the system's, so it never
# takes the place of BrescaOS's own commands; its manuals and info pages too.
# Never root's: root would run what linuxbrew can change. No bash completion:
# its file is linuxbrew's, and sourcing it would run, in every shell, whatever
# a compromised package wrote there.

homebrew_prefix=/var/opt/linuxbrew/brew
if [ "$(id -u)" -ne 0 ] && [ -x "$homebrew_prefix/bin/brew" ]; then
    # A non-login shell reads this again, with the login's PATH.
    case ":$PATH:" in
        *":$homebrew_prefix/bin:"*) ;;
        *)
            PATH=$PATH:$homebrew_prefix/bin:$homebrew_prefix/sbin
            # Their empty entry is man's and info's own folders.
            MANPATH=${MANPATH-}:$homebrew_prefix/share/man
            INFOPATH=$homebrew_prefix/share/info:${INFOPATH-}
            export PATH MANPATH INFOPATH
            ;;
    esac
fi
unset homebrew_prefix
