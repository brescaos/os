#include "install.h"

#include "info.h"
#include "../core/commandline.h"
#include "../core/sources.h"
#include "../output/packageinfoformat.h"
#include "../output/progress.h"
#include "../output/terminal.h"
#include "../../lib/sources/brew/jobs/installformulajob.h"
#include "../../lib/sources/flatpak/jobs/installjob.h"

#include <KLocalizedString>

#include <QCommandLineParser>

#include <cstdio>
#include <memory>
#include <unistd.h>

using namespace Qt::StringLiterals;

int runInstall(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(
        i18n("Installs a package, found as zum info finds it, with its source. It installs as root: without sudo, it asks for "
             "your password first."));
    parser.addPositionalArgument(u"name"_s, i18n("The package's id or name."));
    const QCommandLineOption brewOption(u"brew"_s, i18n("Only Homebrew's formulae."));
    const QCommandLineOption flatpakOption(u"flatpak"_s, i18n("Only Flatpak's apps."));
    const QCommandLineOption yesOption({u"y"_s, u"yes"_s}, i18n("Installs it without showing what it is or asking first."));
    parser.addOptions({brewOption, flatpakOption, yesOption});
    parseArguments(parser, arguments, i18n("Usage: zum install [options] <name>"));
    const QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.isEmpty() || positionalArguments.first().trimmed().isEmpty()) {
        exitWithError(i18n("missing name: what to install."));
    }
    if (positionalArguments.size() > 1) {
        exitWithError(i18n("unexpected argument: %1", positionalArguments.at(1)));
    }
    // It searches as the user who ran sudo: root alone has none.
    if (geteuid() == 0 && qEnvironmentVariableIsEmpty("SUDO_UID")) {
        exitWithError(i18n("run it as your user, with or without sudo."));
    }
    const QString &term = positionalArguments.first();
    const SearchResult package = findPackageOrExit(term, u"zum install"_s, parser.isSet(brewOption), parser.isSet(flatpakOption));
    const PackageInfo info = findInfoOrExit(package);
    if (info.isInstalled) {
        std::printf("%s\n", qPrintable(i18n("%1 (%2) is already installed.", package.name, package.id)));
        return 0;
    }
    if (!parser.isSet(yesOption)) {
        std::fputs(qPrintable(formatInfo(info, Terminal::isTerminal(stdout))), stdout);
        std::fputs("\n", stdout);
        if (!Terminal::isTerminal(stdin)) {
            exitWithError(i18n("there's no terminal to ask on: run it with --yes to install it without asking."));
        }
        if (!Terminal::confirm(i18n("Install %1 (%2) with %3? [y/N]", package.name, package.id, sourceName(package.source)))) {
            return 1;
        }
    }
    if (geteuid() != 0) {
        // sudo asks for the password; the zum it runs finds the package
        // again by its source and id, and doesn't ask again.
        runWithSudo({u"install"_s, u"--yes"_s, u"--"_s + package.source, u"--"_s, package.id});
    }

    // After asking: a question left open doesn't keep zum's timer waiting.
    lockOrExit();
    Progress progress;
    std::unique_ptr<Job> job;
    if (package.source == u"brew"_s) {
        job = std::make_unique<Brew::InstallFormulaJob>(package);
    } else {
        job = std::make_unique<Flatpak::InstallJob>(package);
    }
    progress.follow(*job);
    runJobs({job.get()}, progress);
    return 0;
}
