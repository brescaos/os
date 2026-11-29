#include "info.h"

#include "../commandline.h"
#include "../progress.h"
#include "../search/search.h"
#include "../terminal.h"
#include "../../lib/sources/brew/jobs/info.h"
#include "../../lib/sources/brew/jobs/search.h"
#include "../../lib/sources/flatpak/jobs/info.h"
#include "../../lib/sources/flatpak/jobs/search.h"

#include <KLocalizedString>

#include <QCommandLineParser>
#include <QFileInfo>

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
    const SearchResult package = findPackageOrExit(term, u"zum info"_s, parser.isSet(brewOption), parser.isSet(flatpakOption));
    std::fputs(qPrintable(formatInfo(findInfoOrExit(package))), stdout);
    return 0;
}

SearchResult findPackageOrExit(const QString &term, const QString &command, bool isBrewAsked, bool isFlatpakAsked)
{
    const bool isEverySource = !isBrewAsked && !isFlatpakAsked;
    const bool isBrewInstalled = QFileInfo::exists(Brew::Paths().brew());
    if (isBrewAsked && !isBrewInstalled) {
        exitWithError(i18n("Homebrew isn't installed. An administrator can install it with: sudo zum source install brew"));
    }

    // Only what it finds stays, on stdout: the steps go to stderr, and go.
    Progress progress(stderr, writeToJournal, Progress::FinishedSteps::Hidden);
    QList<SearchJob *> searchJobs;
    Brew::SearchJob brewJob(term);
    if (isBrewAsked || (isEverySource && isBrewInstalled)) {
        progress.follow(brewJob, u"brew"_s);
        searchJobs << &brewJob;
    }
    Flatpak::SearchJob flatpakJob(term);
    if (isFlatpakAsked || isEverySource) {
        progress.follow(flatpakJob, u"flatpak"_s);
        searchJobs << &flatpakJob;
    }
    runJobs(QList<Job *>(searchJobs.cbegin(), searchJobs.cend()), progress);

    QList<SearchResult> results;
    for (const SearchJob *job : std::as_const(searchJobs)) {
        results << job->results();
    }
    const QList<SearchResult> packages = rankResults(term, resultsCalled(term, results));
    if (packages.isEmpty()) {
        exitWithError(i18n("nothing is called \"%1\": search for it with zum search %1", term));
    }
    if (packages.size() > 1) {
        std::fputs(qPrintable(formatResults(packages, Terminal::isTerminal(stdout), Terminal::columns(stdout))), stdout);
        std::fflush(stdout);
        std::fprintf(stderr, "\n%s\n",
                     qPrintable(i18n("Several are called \"%1\": run %2 with one of their ids, or with --brew or --flatpak.", term, command)));
        std::exit(EXIT_FAILURE);
    }
    return packages.first();
}

PackageInfo findInfoOrExit(const SearchResult &package)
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

QString formatInfo(const PackageInfo &info)
{
    QString installed = i18n("no");
    if (info.isInstalled) {
        installed = info.installedVersion.isEmpty() ? i18n("yes") : i18n("yes (%1)", info.installedVersion);
    }
    const QList<std::pair<QString, QString>> fields{
        {i18n("Name"), info.package.name},
        {i18n("Id"), info.package.id},
        {i18n("Source"), info.package.source},
        {i18n("Version"), info.package.version},
        {i18n("Installed"), installed},
        {i18n("License"), info.license},
        {i18n("Download"), info.downloadSize},
        {i18n("Homepage"), info.homepage},
        {i18n("Dependencies"), info.dependencies.join(u", "_s)},
        {i18n("Description"), info.package.description},
    };
    qsizetype labelWidth = 0;
    for (const auto &[label, value] : fields) {
        labelWidth = qMax(labelWidth, label.size() + 1);
    }
    QString text;
    for (const auto &[label, value] : fields) {
        if (!value.isEmpty()) {
            text += (label + u':').leftJustified(labelWidth + 2) + Terminal::cleanLine(value) + u'\n';
        }
    }
    return text;
}
