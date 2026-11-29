// The programs zum runs for Flatpak: the system's by default; a test's only
// through the constructor of what uses them (zum runs as root).
#pragma once

#include <QString>

namespace Flatpak
{

struct Paths {
    // Every program by its full path, never looked up in PATH.
    QString flatpak = QStringLiteral("/usr/bin/flatpak");
    QString systemdRun = QStringLiteral("/usr/bin/systemd-run");
    QString systemctl = QStringLiteral("/usr/bin/systemctl");
};

}
