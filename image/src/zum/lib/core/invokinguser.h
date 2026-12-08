// The user who ran zum as root through sudo (SUDO_UID) or pkexec
// (PKEXEC_UID: zum-desktop installs through it). Only what runs as root
// sets them for a program that runs as root, so they're trusted then.
#pragma once

#include <sys/types.h>

#include <optional>

// Their uid, sudo's first, if zum runs as root and either says one; none
// otherwise. Root's own (0) too: the caller decides.
std::optional<uid_t> invokingUserId();
