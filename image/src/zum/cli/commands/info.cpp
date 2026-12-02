#include "info.h"

#include "../core/commandline.h"
#include "../core/sources.h"
#include "../output/packageinfoformat.h"
#include "../output/packagetable.h"
#include "../output/progress.h"
#include "../output/terminal.h"
#include "../../lib/packages/ranking.h"
#include "../../lib/sources/brew/jobs/infojob.h"
#include "../../lib/sources/brew/jobs/searchjob.h"
#include "../../lib/sources/flatpak/jobs/infojob.h"
#include "../../lib/sources/flatpak/jobs/searchjob.h"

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
    const Package package = findPackageOrExit(term, u"zum info"_s, parser.isSet(brewOption), parser.isSet(flatpakOption));
    std::fputs(qPrintable(formatInfo(findInfoOrExit(package), Terminal::isTerminal(stdout))), stdout);
    return 0;
}

Package findPackageOrExit(const QString &term, const QString &command, bool isBrewAsked, bool isFlatpakAsked)
{
    const UsedSources sources = usedSourcesOrExit(isBrewAsked, isFlatpakAsked);
    if (!sources.isBrewUsed && !sources.isFlatpakUsed) {
        exitWithError(noSourceEnabledError());
    }

    // Only what it finds stays, on stdout: the steps go to stderr, and go.
    Progress progress(stderr, writeToJournal, Progress::FinishedSteps::Hidden);
    QList<SearchJob *> searchJobs;
    Brew::SearchJob brewJob(term);
    if (sources.isBrewUsed) {
        progress.follow(brewJob, u"brew"_s);
        searchJobs << &brewJob;
    }
    Flatpak::SearchJob flatpakJob(term);
    if (sources.isFlatpakUsed) {
        progress.follow(flatpakJob, u"flatpak"_s);
        searchJobs << &flatpakJob;
    }
    runJobs(QList<Job *>(searchJobs.cbegin(), searchJobs.cend()), progress);

    QList<Package> results;
    for (const SearchJob *job : std::as_const(searchJobs)) {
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
    std::unique_ptr<InfoJob> infoJob;
    if (package.source == u"brew"_s) {
        infoJob = std::make_unique<Brew::InfoJob>(package);
    } else {
        infoJob = std::make_unique<Flatpak::InfoJob>(package);
    }
    progress.follow(*infoJob, package.source);
    runJobs({infoJob.get()}, progress);
    return infoJob->info();
}
