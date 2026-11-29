#include "search.h"

#include "../commandline.h"
#include "../progress.h"
#include "../sources.h"
#include "../terminal.h"
#include "../../lib/sources/brew/jobs/search.h"
#include "../../lib/sources/flatpak/jobs/search.h"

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
    QList<SearchResult> results;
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
        std::fputs(qPrintable(formatResults(rankResults(term, results), Terminal::isTerminal(stdout), Terminal::columns(stdout))),
                   stdout);
    }
    std::fflush(stdout);
    exitIfAnyFailed(jobs, progress);
    return 0;
}

QString formatResults(const QList<SearchResult> &results, bool isTerminal, int columns)
{
    QList<QStringList> rows{{i18n("Name"), i18n("Id"), i18n("Version"), i18n("Source"), i18n("Description")}};
    for (const SearchResult &result : results) {
        rows << QStringList{result.name, result.id, result.version, result.source, result.description};
        for (QString &field : rows.last()) {
            field = Terminal::cleanLine(field);
        }
    }
    // Every column as wide as its widest field, but the description, last.
    QList<qsizetype> widths(rows.first().size() - 1, 0);
    for (const QStringList &row : std::as_const(rows)) {
        for (qsizetype column = 0; column < widths.size(); ++column) {
            widths[column] = qMax(widths.at(column), row.at(column).size());
        }
    }
    const qsizetype separatorWidth = 2;
    qsizetype descriptionColumn = 0;
    for (const qsizetype width : std::as_const(widths)) {
        descriptionColumn += width + separatorWidth;
    }
    const qsizetype descriptionWidth = columns - descriptionColumn;

    QString table;
    for (qsizetype index = 0; index < rows.size(); ++index) {
        const QStringList &row = rows.at(index);
        QString line;
        for (qsizetype column = 0; column < widths.size(); ++column) {
            line += row.at(column).leftJustified(widths.at(column) + separatorWidth);
        }
        QString description = row.last();
        if (isTerminal && description.size() > descriptionWidth) {
            description = description.left(qMax(descriptionWidth - 3, 0)).trimmed() + u"..."_s;
        }
        line = (line + description).trimmed();
        table += (isTerminal && index == 0 ? u"\x1b[1m"_s + line + u"\x1b[0m"_s : line) + u'\n';
    }
    return table;
}
