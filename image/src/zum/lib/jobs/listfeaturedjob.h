// What every source's featured packages share, which zum-desktop's Explore
// page shows: the job that finds those of the source's list
// (../packages/featuredlist.h) in the source.
#pragma once

#include "../core/job.h"
#include "../packages/package.h"

#include <QList>
#include <QStringList>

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
