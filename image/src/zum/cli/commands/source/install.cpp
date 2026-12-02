#include "install.h"

#include "source.h"
#include "../../core/arguments.h"
#include "../../core/jobrunner.h"
#include "../../core/lock.h"
#include "../../core/privileges.h"
#include "../../output/progress.h"
#include "../../output/terminal.h"
#include "../../../lib/core/settings.h"
#include "../../../lib/sources/brew/jobs/analyticsjob.h"
#include "../../../lib/sources/brew/jobs/installjob.h"

#include <KLocalizedString>

#include <QCommandLineParser>

#include <cstdio>

using namespace Qt::StringLiterals;

int runSourceInstall(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("Installs a source of software and enables it."));
    parser.addPositionalArgument(u"source"_s, i18n("The source to install: brew (Homebrew)."));
    parseArguments(parser, arguments, i18n("Usage: zum source install [options] <source>"));
    checkSource(parser.positionalArguments());
    requireRoot(i18n("run it with sudo: sudo zum source install brew"));
    acquireLock();

    Progress progress;
    Brew::InstallJob job;
    progress.follow(job);
    runJobs({&job}, progress);
    // Installed, it's enabled (zum source enable brew).
    if (!Settings::setSourceEnabled(u"brew"_s, true)) {
        progress.showWarning(i18n("%1 couldn't be written.", Settings::systemPath));
    }

    // Off until someone says yes: without a terminal to ask on, they stay off.
    if (job.hasInstalledHomebrew() && Terminal::isTerminal(stdin)) {
        std::puts("");
        if (Terminal::confirm(i18n("Share anonymous usage data with Homebrew (%1)? [y/N]", u"https://docs.brew.sh/Analytics"_s))) {
            Brew::AnalyticsJob analytics(true);
            analytics.setAutoDelete(false);
            progress.follow(analytics);
            if (!analytics.exec()) {
                progress.showWarning(analytics.errorText());
            }
        }
    }
    std::puts(qPrintable(i18n("Run 'brew help' to get started. Its documentation: %1", u"https://docs.brew.sh"_s)));
    std::puts(qPrintable(i18n("Installation log: %1", logCommand())));
    std::puts("");
    // The color ends before the newline: a line the newline scrolls in would
    // take it.
    const bool isTerminal = Terminal::isTerminal(stdout);
    std::printf("%s%s%s\n", isTerminal ? "\x1b[1;32m" : "",
                qPrintable(i18n("Homebrew is ready for every user. Open a new terminal to start using brew.")), isTerminal ? "\x1b[0m" : "");
    return 0;
}
