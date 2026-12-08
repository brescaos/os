#include "info.h"

#include "../core/arguments.h"
#include "../core/error.h"
#include "../core/jobrunner.h"
#include "../core/privileges.h"
#include "../core/sources.h"
#include "../output/packageinfoformat.h"
#include "../output/packagetable.h"
#include "../output/progress.h"
#include "../output/terminal.h"
#include "../../lib/packages/ranking.h"
#include "../../lib/sources/sources.h"

#include <KLocalizedString>

#include <QCommandLineParser>

#include <cstdio>
#include <memory>

using namespace Qt::StringLiterals;

int runInfo(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(
        i18n("Shows what a package is, found by its id or its name; for Flatpak, also by its id's last part (firefox, of "
             "org.mozilla.firefox). If several are called so, lists them."));
    parser.addPositionalArgument(u"id"_s, i18n("The package's id or name."));
    addSourceOptions(parser);
    parseArguments(parser, arguments, i18n("Usage: zum info [options] <id>"));
    const QString term = takeOnlyArgument(parser, i18n("missing id: what to show."));
    requireUser(i18n("zum info doesn't need sudo: run it as your user."));
    const Package package = findPackage(term, u"zum info"_s, sourcesAskedIn(parser));
    std::fputs(qPrintable(formatInfo(findInfo(package), Terminal::isTerminal(stdout))), stdout);
    return 0;
}

Package findPackage(const QString &term, const QString &command, const QList<const Source *> &askedSources)
{
    const QList<const Source *> sources = usedSources(askedSources);
    if (sources.isEmpty()) {
        throw ZumError{noSourceEnabledError()};
    }

    // Only what it finds stays, on stdout: the steps go to stderr, and go.
    Progress progress(stderr, writeToJournal, Progress::FinishedSteps::Hidden);
    const auto searchJobs = createJobs<SearchJob>(sources, progress, [&term](const Source &source) {
        return source.createSearchJob(term);
    });
    runJobs(jobList(searchJobs), progress);

    QList<Package> results;
    for (const std::unique_ptr<SearchJob> &job : searchJobs) {
        results << job->results();
    }
    return choosePackage(term, command, results, i18n("nothing is called \"%1\": search for it with zum search %1", term));
}

Package choosePackage(const QString &term, const QString &command, const QList<Package> &packages, const QString &noneError)
{
    const QList<Package> called = rankPackages(term, packagesCalled(term, packages));
    if (called.isEmpty()) {
        throw ZumError{noneError};
    }
    if (called.size() > 1) {
        std::fputs(qPrintable(formatPackageTable(called, Terminal::isTerminal(stdout), Terminal::columns(stdout))), stdout);
        std::fflush(stdout);
        const QString severalError =
            i18n("Several are called \"%1\": run %2 with one of their ids, or with --brew or --flatpak.", term, command);
        std::fprintf(stderr, "\n%s\n", qPrintable(severalError));
        throw ZumError{.message = severalError, .isAlreadyShown = true};
    }
    return called.first();
}

PackageInfo findInfo(const Package &package)
{
    Progress progress(stderr, writeToJournal, Progress::FinishedSteps::Hidden);
    const std::unique_ptr<InfoJob> infoJob = Sources::find(package.source)->createInfoJob(package);
    progress.follow(*infoJob, package.source);
    runJobs({infoJob.get()}, progress);
    return infoJob->info();
}
