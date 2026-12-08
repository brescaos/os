// What every source's list of what's installed shares: its job, which finds
// packages (../packages/package.h).
#pragma once

#include "../core/job.h"
#include "../packages/package.h"

#include <QList>

// Lists what its source has installed, as the user: never as root.
class ListInstalledJob : public Job
{
    Q_OBJECT

public:
    // What it found, once it has finished without an error; each one's
    // version the installed one's.
    virtual QList<Package> packages() const = 0;

protected:
    explicit ListInstalledJob(QObject *parent);
};
