// What every source's search shares: its job, which finds packages
// (../packages/package.h).
#pragma once

#include "../core/job.h"
#include "../packages/package.h"

#include <QList>
#include <QString>

// Looks for term in its source's catalog, as the user: never as root.
class SearchJob : public Job
{
    Q_OBJECT

public:
    // What it found, once it has finished without an error.
    virtual QList<Package> results() const = 0;

protected:
    SearchJob(const QString &term, QObject *parent);

    const QString m_term;
};
