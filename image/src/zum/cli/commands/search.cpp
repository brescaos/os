#include "search.h"

#include "../core/commandline.h"
#include "../core/sources.h"
#include "../output/packagetable.h"
#include "../output/progress.h"
#include "../output/terminal.h"
#include "../../lib/packages/ranking.h"
#include "../../lib/sources/brew/jobs/searchjob.h"
#include "../../lib/sources/flatpak/jobs/searchjob.h"

#include <KLocalizedString>

#include <QCommandLineParser>

#include <cstdio>
#include <unistd.h>

using namespace Qt::StringLiterals;

int runSearch(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(
        i18n("Searches the catalogs of the sources of software, at once: Homebrew's if it's installed, and Flatpak's; only the "
             "enabled ones."));
    parser.addPositionalArgument(u"name"_s, i18n("What to look for."));
    parseArguments(parser, arguments, i18n("Usage: zum search [options] <name>"));
    const QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.isEmpty() || positionalArguments.first().trimmed().isEmpty()) {
        exitWithError(i18n("missing name: what to search for."));
    }
    if (positionalArguments.size() > 1) {
        exitWithError(i18n("unexpected argument: %1", positionalArguments.at(1)));
    }
    if (geteuid() == 0) {
        exitWithError(i18n("zum search doesn't need sudo: run it as your user."));
    }
    const QString &term = positionalArguments.first();

    // Only its results stay, on stdout: the steps go to stderr, and go.
    Progress progress(stderr, writeToJournal, Progress::FinishedSteps::Hidden);
    QList<SearchJob *> searchJobs;
    const UsedSources sources = usedSourcesOrExit(false, false);
    if (!sources.isBrewUsed && !sources.isFlatpakUsed) {
        exitWithError(noSourceEnabledError());
    }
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
    const QList<Job *> jobs(searchJobs.cbegin(), searchJobs.cend());
    waitForJobs(jobs);

    // What the sources that answered found, before what failed.
    QList<Package> results;
    bool hasAnySucceeded = false;
    for (const SearchJob *job : std::as_const(searchJobs)) {
        if (job->error() == 0) {
            hasAnySucceeded = true;
            results << job->results();
        }
    }
    if (hasAnySucceeded && results.isEmpty()) {
        std::printf("%s\n", qPrintable(i18n("No results for \"%1\".", term)));
    } else if (hasAnySucceeded) {
        std::fputs(qPrintable(formatPackageTable(rankPackages(term, results), Terminal::isTerminal(stdout), Terminal::columns(stdout))),
                   stdout);
    }
    std::fflush(stdout);
    exitIfAnyFailed(jobs, progress);
    return 0;
}
