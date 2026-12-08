// What every source's information about a package shares: its job, which
// finds its PackageInfo (../packages/package.h).
#pragma once

#include "../core/job.h"
#include "../packages/package.h"

// Finds out about package, which searching its source found, as the user:
// never as root.
class InfoJob : public Job
{
    Q_OBJECT

public:
    // What it found, once it has finished without an error.
    virtual PackageInfo info() const = 0;

protected:
    InfoJob(const Package &package, QObject *parent);

    const Package m_package;
};
