#include "info.h"

#include "../core/commandline.h"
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
#include <cstdlib>
#include <memory>
#include <unistd.h>

using namespace Qt::StringLiterals;

int runInfo(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(
        i18n("Shows what a package is, found by its id or its name; for Flatpak, also by its id's last part (firefox, of "
             "org.mozilla.firefox). If several are called so, lists them."));
    parser.addPositionalArgument(u"id"_s, i18n("The package's id or name."));
    const QCommandLineOption brewOption(u"brew"_s, i18n("Only Homebrew's formulae."));
    const QCommandLineOption flatpakOption(u"flatpak"_s, i18n("Only Flatpak's apps."));
    parser.addOptions({brewOption, flatpakOption});
    parseArguments(parser, arguments, i18n("Usage: zum info [options] <id>"));
    const QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.isEmpty() || positionalArguments.first().trimmed().isEmpty()) {
        exitWithError(i18n("missing id: what to show."));
    }
    if (positionalArguments.size() > 1) {
        exitWithError(i18n("unexpected argument: %1", positionalArguments.at(1)));
    }
    if (geteuid() == 0) {
        exitWithError(i18n("zum info doesn't need sudo: run it as your user."));
    }
    const QString &term = positionalArguments.first();
    const Package package = findPackageOrExit(term, u"zum info"_s, sourcesAskedIn(parser));
    std::fputs(qPrintable(formatInfo(findInfoOrExit(package), Terminal::isTerminal(stdout))), stdout);
    return 0;
}

Package findPackageOrExit(const QString &term, const QString &command, const QList<const Source *> &askedSources)
{
    const QList<const Source *> sources = usedSourcesOrExit(askedSources);
    if (sources.isEmpty()) {
        exitWithError(noSourceEnabledError());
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
    return choosePackageOrExit(term, command, results, i18n("nothing is called \"%1\": search for it with zum search %1", term));
}

Package choosePackageOrExit(const QString &term, const QString &command, const QList<Package> &packages,
                                 const QString &noneError)
{
    const QList<Package> called = rankPackages(term, packagesCalled(term, packages));
    if (called.isEmpty()) {
        exitWithError(noneError);
    }
    if (called.size() > 1) {
        std::fputs(qPrintable(formatPackageTable(called, Terminal::isTerminal(stdout), Terminal::columns(stdout))), stdout);
        std::fflush(stdout);
        std::fprintf(stderr, "\n%s\n",
                     qPrintable(i18n("Several are called \"%1\": run %2 with one of their ids, or with --brew or --flatpak.", term, command)));
        std::exit(EXIT_FAILURE);
    }
    return called.first();
}

PackageInfo findInfoOrExit(const Package &package)
{
    Progress progress(stderr, writeToJournal, Progress::FinishedSteps::Hidden);
    const std::unique_ptr<InfoJob> infoJob = Sources::find(package.source)->createInfoJob(package);
    progress.follow(*infoJob, package.source);
    runJobs({infoJob.get()}, progress);
    return infoJob->info();
}
