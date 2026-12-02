#include "search.h"

#include "../core/commandline.h"
#include "../core/sources.h"
#include "../output/packagetable.h"
#include "../output/progress.h"
#include "../output/terminal.h"
#include "../../lib/packages/ranking.h"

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
    const QList<const Source *> sources = usedSourcesOrExit({});
    if (sources.isEmpty()) {
        exitWithError(noSourceEnabledError());
    }
    const auto searchJobs = createJobs<SearchJob>(sources, progress, [&term](const Source &source) {
        return source.createSearchJob(term);
    });
    const QList<Job *> jobs = jobList(searchJobs);
    waitForJobs(jobs);

    // What the sources that answered found, before what failed.
    QList<Package> results;
    bool hasAnySucceeded = false;
    for (const std::unique_ptr<SearchJob> &job : searchJobs) {
        if (job->error() == 0) {
            hasAnySucceeded = true;
            results << job->results();
        }
    }
    if (hasAnySucceeded && results.isEmpty()) {
        std::printf("%s\n", qPrintable(i18n("No results for \"%1\".", term)));
    } else if (hasAnySucceeded) {
        const QString table = formatPackageTable(rankPackages(term, results), Terminal::isTerminal(stdout), Terminal::columns(stdout));
        std::fputs(qPrintable(table), stdout);
    }
    std::fflush(stdout);
    exitIfAnyFailed(jobs, progress);
    return 0;
}
