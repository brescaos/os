// What every source's featured packages share, which zum-desktop's Explore
// page shows: each source's fixed list (featured.conf), the job that finds
// them in the source, and what it finds, normalized.
#pragma once

#include "searchjob.h"

#include <QStringList>

struct FeaturedPackage {
    SearchResult package;
    // An image of its icon, where its source has one (Flatpak's AppStream
    // catalog); else empty.
    QString iconPath;
    bool isInstalled = false;
};

namespace Featured
{

inline const QString systemPath = QStringLiteral("/usr/share/zum/featured.conf");

// The ids of source's (brew, flatpak) featured packages in the list at path,
// in its order.
QStringList ids(const QString &source, const QString &path = systemPath);

}

// Finds its source's featured packages, as the user: never as root. Those
// the source doesn't have are left out.
class ListFeaturedJob : public Job
{
    Q_OBJECT

public:
    // What it found, once it has finished without an error, in the order of
    // the ids.
    virtual QList<FeaturedPackage> packages() const = 0;

protected:
    ListFeaturedJob(const QStringList &ids, QObject *parent);

    const QStringList m_ids;
};
