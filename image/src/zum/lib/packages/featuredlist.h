// Each source's fixed list of featured packages, which zum-desktop's Explore
// page shows (featured.conf).
#pragma once

#include <QString>
#include <QStringList>

namespace Featured
{

inline const QString systemPath = QStringLiteral("/usr/share/zum/featured.conf");

// The ids of source's (brew, flatpak) featured packages in the list at path,
// in its order.
QStringList ids(const QString &source, const QString &path = systemPath);

}
