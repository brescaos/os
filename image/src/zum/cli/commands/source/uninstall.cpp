#include "uninstall.h"

#include "source.h"
#include "../../core/arguments.h"
#include "../../core/error.h"
#include "../../core/jobrunner.h"
#include "../../core/lock.h"
#include "../../core/privileges.h"
#include "../../output/progress.h"
#include "../../output/terminal.h"
#include "../../../lib/core/settings.h"
#include "../../../lib/sources/brew/jobs/uninstalljob.h"

#include <KLocalizedString>

#include <QCommandLineParser>

using namespace Qt::StringLiterals;

int runSourceUninstall(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("Removes a source of software and everything installed from it, for every user."));
    parser.addPositionalArgument(u"source"_s, i18n("The source to remove: brew (Homebrew)."));
    const QCommandLineOption yesOption({u"y"_s, u"yes"_s}, i18n("Removes it without asking first."));
    parser.addOption(yesOption);
    parseArguments(parser, arguments, i18n("Usage: zum source uninstall [options] <source>"));
    checkSource(parser.positionalArguments());
    requireRoot(i18n("run it with sudo: sudo zum source uninstall brew"));
    if (!parser.isSet(yesOption)) {
        if (!Terminal::isTerminal(stdin)) {
            throw ZumError{i18n("there's no terminal to ask on: run it with --yes to remove Homebrew without asking.")};
        }
        if (!Terminal::confirm(i18n("Remove Homebrew and everything installed with it, for every user? [y/N]"))) {
            return 1;
        }
    }

    // After asking: a question left open doesn't keep zum's timer waiting.
    acquireLock();
    Progress progress;
    Brew::UninstallJob job;
    progress.follow(job);
    runJobs({&job}, progress);
    // Removed, it's disabled: enabling it waits for installing it again.
    if (!Settings::setSourceEnabled(u"brew"_s, false)) {
        progress.showWarning(i18n("%1 couldn't be written.", Settings::systemPath));
    }
    return 0;
}
