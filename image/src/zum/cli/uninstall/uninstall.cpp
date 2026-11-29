#include "uninstall.h"

#include "../commandline.h"
#include "../info/info.h"
#include "../progress.h"
#include "../terminal.h"
#include "../../lib/sources/brew/jobs/listinstalled.h"
#include "../../lib/sources/brew/jobs/uninstallformula.h"
#include "../../lib/sources/flatpak/jobs/listinstalled.h"
#include "../../lib/sources/flatpak/jobs/uninstall.h"

#include <KLocalizedString>

#include <QCommandLineParser>
#include <QFileInfo>

#include <memory>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{

// The installed package called term, among what the sources asked for (every
// one if neither) have installed: not what their catalogs have, which may no
// longer have it. Exits as choosePackageOrExit() does.
SearchResult findInstalledPackageOrExit(const QString &term, bool isBrewAsked, bool isFlatpakAsked)
{
    const bool isEverySource = !isBrewAsked && !isFlatpakAsked;
    const bool isBrewInstalled = QFileInfo::exists(Brew::Paths().brew());
    if (isBrewAsked && !isBrewInstalled) {
        exitWithError(i18n("Homebrew isn't installed. An administrator can install it with: sudo zum source install brew"));
    }

    // The steps go to stderr, and go.
    Progress progress(stderr, writeToJournal, Progress::FinishedSteps::Hidden);
    QList<ListInstalledJob *> listJobs;
    Brew::ListInstalledJob brewJob;
    if (isBrewAsked || (isEverySource && isBrewInstalled)) {
        progress.follow(brewJob, u"brew"_s);
        listJobs << &brewJob;
    }
    Flatpak::ListInstalledJob flatpakJob;
    if (isFlatpakAsked || isEverySource) {
        progress.follow(flatpakJob, u"flatpak"_s);
        listJobs << &flatpakJob;
    }
    runJobs(QList<Job *>(listJobs.cbegin(), listJobs.cend()), progress);

    QList<SearchResult> packages;
    for (const ListInstalledJob *job : std::as_const(listJobs)) {
        packages << job->packages();
    }
    return choosePackageOrExit(term, u"zum uninstall"_s, packages, i18n("nothing installed is called \"%1\".", term));
}

}

int runUninstall(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(
        i18n("Removes an installed package, found by its id or its name as zum info finds it, with its source, then what "
             "nothing uses any more. It removes as root: without sudo, it asks for your password first."));
    parser.addPositionalArgument(u"name"_s, i18n("The package's id or name."));
    const QCommandLineOption brewOption(u"brew"_s, i18n("Only Homebrew's formulae."));
    const QCommandLineOption flatpakOption(u"flatpak"_s, i18n("Only Flatpak's apps."));
    const QCommandLineOption yesOption({u"y"_s, u"yes"_s}, i18n("Removes it without asking first."));
    parser.addOptions({brewOption, flatpakOption, yesOption});
    parseArguments(parser, arguments, i18n("Usage: zum uninstall [options] <name>"));
    const QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.isEmpty() || positionalArguments.first().trimmed().isEmpty()) {
        exitWithError(i18n("missing name: what to remove."));
    }
    if (positionalArguments.size() > 1) {
        exitWithError(i18n("unexpected argument: %1", positionalArguments.at(1)));
    }
    // It lists as the user who ran sudo: root alone has none.
    if (geteuid() == 0 && qEnvironmentVariableIsEmpty("SUDO_UID")) {
        exitWithError(i18n("run it as your user, with or without sudo."));
    }
    const SearchResult package =
        findInstalledPackageOrExit(positionalArguments.first(), parser.isSet(brewOption), parser.isSet(flatpakOption));
    if (!parser.isSet(yesOption)) {
        if (!Terminal::isTerminal(stdin)) {
            exitWithError(i18n("there's no terminal to ask on: run it with --yes to remove it without asking."));
        }
        const QString sourceName = package.source == u"brew"_s ? u"Homebrew"_s : u"Flatpak"_s;
        if (!Terminal::confirm(i18n("Remove %1 (%2) with %3? [y/N]", package.name, package.id, sourceName))) {
            return 1;
        }
    }
    if (geteuid() != 0) {
        // sudo asks for the password; the zum it runs finds the package
        // again by its source and id, and doesn't ask again.
        runWithSudo({u"uninstall"_s, u"--yes"_s, u"--"_s + package.source, u"--"_s, package.id});
    }

    // After asking: a question left open doesn't keep zum's timer waiting.
    lockOrExit();
    Progress progress;
    std::unique_ptr<Job> job;
    if (package.source == u"brew"_s) {
        job = std::make_unique<Brew::UninstallFormulaJob>(package);
    } else {
        job = std::make_unique<Flatpak::UninstallJob>(package);
    }
    progress.follow(*job);
    runJobs({job.get()}, progress);
    return 0;
}
