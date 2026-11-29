// What every source's search shares: its job, the results it finds,
// normalized, and how they rank, whatever their source.
#pragma once

#include "job.h"

#include <QList>
#include <QString>

struct SearchResult {
    // The source's name in zum: "brew", "flatpak".
    QString source;
    // What installs it, unique in its source.
    QString id;
    QString name;
    QString version;
    QString description;
};

// Looks for term in its source's catalog, as the user: never as root.
class SearchJob : public Job
{
    Q_OBJECT

public:
    // What it found, once it has finished without an error.
    virtual QList<SearchResult> results() const = 0;

protected:
    SearchJob(const QString &term, QObject *parent);

    const QString m_term;
};

// results, the best for term first: its name or id is term, then starts
// with it, then contains it, then the rest (what the source found in the
// description), without case; within each, the shorter name first, then by
// name, then as they came.
QList<SearchResult> rankResults(const QString &term, QList<SearchResult> results);
