// The programs zum runs for Flatpak and the folders it reads: the system's by
// default; a test's only through the constructor of what uses them (zum runs
// as root).
#pragma once

#include <QString>
#include <QSysInfo>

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
    // Where Flatpak exports what its installed apps give the system: their
    // menu entries, share/applications/<id>.desktop, and their icons.
    QString exportsFolder = QStringLiteral("/var/lib/flatpak/exports");

    // The remote's catalog, appstream.xml, and its icons, icons/<size>x<size>/,
    // for this computer's architecture: Flatpak's name of it (Qt says arm64
    // for aarch64).
    QString activeAppstreamFolder() const
    {
        const QString architecture = QSysInfo::currentCpuArchitecture();
        return appstreamFolder + u'/' + remote + u'/' + (architecture == u"arm64" ? QStringLiteral("aarch64") : architecture)
            + u"/active";
    }
};

}
