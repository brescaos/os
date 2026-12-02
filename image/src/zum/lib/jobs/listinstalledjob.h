// What every source's list of what's installed shares: its job and the
// packages, normalized as searching finds them (searchjob.h).
#pragma once

#include "searchjob.h"

// Lists what its source has installed, as the user: never as root.
class ListInstalledJob : public Job
{
    Q_OBJECT

public:
    // What it found, once it has finished without an error; each one's
    // version the installed one's.
    virtual QList<SearchResult> packages() const = 0;

protected:
    explicit ListInstalledJob(QObject *parent);
};
