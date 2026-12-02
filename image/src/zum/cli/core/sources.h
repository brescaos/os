// Which sources a command uses, and the errors that say why one can't be.
#pragma once

#include "../output/progress.h"
#include "../../lib/sources/source.h"

#include <QList>
#include <QString>

#include <functional>
#include <memory>
#include <vector>

class QCommandLineParser;

// The sources whose option (--brew, --flatpak: their ids) parser has.
QList<const Source *> sourcesAskedIn(const QCommandLineParser &parser);

// The sources a command that reads their catalogs uses: those asked for
// (--brew, --flatpak), or, if none is, every used one (Sources::used()).
// Exits with an error if one asked for isn't installed or is disabled.
QList<const Source *> usedSourcesOrExit(const QList<const Source *> &askedSources);

// The error for source not being installed, saying how to install it.
QString notInstalledError(const Source &source);

// The error for source not being enabled, saying how to enable it.
QString disabledError(const Source &source);

// The error for no source being enabled, for what reads their catalogs.
QString noSourceEnabledError();

// A job for each of sources, made by createJob, that progress follows under
// its source's id: jobs at once.
template<typename SourceJob>
std::vector<std::unique_ptr<SourceJob>> createJobs(const QList<const Source *> &sources, Progress &progress,
                                                   const std::function<std::unique_ptr<SourceJob>(const Source &)> &createJob)
{
    std::vector<std::unique_ptr<SourceJob>> jobs;
    for (const Source *source : sources) {
        jobs.push_back(createJob(*source));
        progress.follow(*jobs.back(), source->id());
    }
    return jobs;
}

// jobs, as runJobs() and waitForJobs() take them.
template<typename SourceJob>
QList<Job *> jobList(const std::vector<std::unique_ptr<SourceJob>> &jobs)
{
    QList<Job *> list;
    for (const std::unique_ptr<SourceJob> &job : jobs) {
        list << job.get();
    }
    return list;
}
