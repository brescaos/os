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
    std::fputs(qPrintable(formatInfo(findInfoOrExit(package), Terminal::isTerminal(stdout))), stdout);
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
    return choosePackageOrExit(term, command, results, i18n("nothing is called \"%1\": search for it with zum search %1", term));
}

SearchResult choosePackageOrExit(const QString &term, const QString &command, const QList<SearchResult> &packages,
                                 const QString &noneError)
{
    const QList<SearchResult> called = rankResults(term, resultsCalled(term, packages));
    if (called.isEmpty()) {
        exitWithError(noneError);
    }
    if (called.size() > 1) {
        std::fputs(qPrintable(formatResults(called, Terminal::isTerminal(stdout), Terminal::columns(stdout))), stdout);
        std::fflush(stdout);
        std::fprintf(stderr, "\n%s\n",
                     qPrintable(i18n("Several are called \"%1\": run %2 with one of their ids, or with --brew or --flatpak.", term, command)));
        std::exit(EXIT_FAILURE);
    }
    return called.first();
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

QString formatInfo(const PackageInfo &info, bool isTerminal)
{
    // On a terminal, the labels in gray and the name in bold; elsewhere
    // "Label: value", for scripts.
    const auto color = [isTerminal](const QString &text, const QString &code) {
        return isTerminal ? u"\x1b["_s + code + u'm' + text + u"\x1b[0m"_s : text;
    };
    // What the source says, cleaned, or "unknown", gray and italic.
    const auto shown = [&color](const QString &value) {
        return value.isEmpty() ? color(i18n("unknown"), u"3;90"_s) : Terminal::cleanLine(value);
    };
    // Green, or yellow with an update to install.
    QString installed = i18n("no");
    if (info.isInstalled) {
        installed = info.installedVersion.isEmpty() ? i18n("yes") : i18n("yes (%1)", shown(info.installedVersion));
        if (info.isUpdateAvailable == true) {
            installed = color(i18n("%1, update available", installed), u"33"_s);
        } else if (info.isUpdateAvailable == false) {
            installed = color(i18n("%1, up to date", installed), u"32"_s);
        } else {
            installed = color(installed, u"32"_s);
        }
    }
    QStringList dependencies;
    for (const QString &dependency : info.dependencies) {
        dependencies << shown(dependency);
    }
    // A value per line: the dependencies, one under another.
    const QList<std::pair<QString, QStringList>> fields{
        {i18n("Name"), {color(shown(info.package.name), u"1"_s)}},
        {i18n("Id"), {shown(info.package.id)}},
        {i18n("Description"), {shown(info.package.description)}},
        {i18n("Source"), {shown(info.package.source)}},
        {i18n("Version"), {shown(info.package.version)}},
        {i18n("Installed"), {installed}},
        {i18n("License"), {shown(info.license)}},
        {i18n("Download size"), {shown(info.downloadSize)}},
        {i18n("Homepage"), {shown(info.homepage)}},
        {i18n("Dependencies"), dependencies.isEmpty() ? QStringList{shown({})} : dependencies},
    };
    qsizetype labelWidth = 0;
    for (const auto &[label, values] : fields) {
        labelWidth = qMax(labelWidth, label.size() + (isTerminal ? 0 : 1));
    }
    QString text;
    for (const auto &[label, values] : fields) {
        text += color((isTerminal ? label : label + u':').leftJustified(labelWidth + 2), u"90"_s) + values.first() + u'\n';
        for (const QString &value : values.mid(1)) {
            text += QString(labelWidth + 2, u' ') + value + u'\n';
        }
    }
    return text;
}
