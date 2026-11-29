// The programs zum runs for Flatpak and the folders it reads: the system's by
// default; a test's only through the constructor of what uses them (zum runs
// as root).
#pragma once

#include <QString>

namespace Flatpak
{

// The remote whose apps zum shows: BrescaOS's only one (image/assets/flatpak/).
inline const QString remote = QStringLiteral("flathub");

struct Paths {
    // Every program by its full path, never looked up in PATH.
    QString flatpak = QStringLiteral("/usr/bin/flatpak");
    QString systemdRun = QStringLiteral("/usr/bin/systemd-run");
    QString systemctl = QStringLiteral("/usr/bin/systemctl");
    // Where Flatpak keeps each remote's AppStream catalog, as
    // <remote>/<arch>/active/appstream.xml.
    QString appstreamFolder = QStringLiteral("/var/lib/flatpak/appstream");
};

}
