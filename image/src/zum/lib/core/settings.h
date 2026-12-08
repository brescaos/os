// zum's settings for the whole system, in /etc/zum/zum.conf: root's, which
// everyone reads; in /etc, so updates keep it. Today which sources are
// enabled, group [Sources], a key each (flatpak=false): what a command
// searches; every one is unless it says no.
#pragma once

#include <QString>

namespace Settings
{

inline const QString systemPath = QStringLiteral("/etc/zum/zum.conf");

// Whether source (brew, flatpak) is enabled in the settings at path.
bool isSourceEnabled(const QString &source, const QString &path = systemPath);

// Writes whether source is enabled, creating the settings and their folder
// if they aren't there; false if it can't. Run as root.
bool setSourceEnabled(const QString &source, bool isEnabled, const QString &path = systemPath);

}
