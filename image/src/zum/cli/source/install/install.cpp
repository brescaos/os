#include "install.h"

#include "../../commandline.h"
#include "../../progress.h"
#include "../../terminal.h"
#include "../../../lib/sources/brew/jobs/analytics.h"
#include "../../../lib/sources/brew/jobs/install.h"
#include "../source.h"

#include <KLocalizedString>

#include <QCommandLineParser>

#include <cstdio>
#include <unistd.h>

using namespace Qt::StringLiterals;

int runSourceInstall(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("Installs a source of software and enables it."));
    parser.addPositionalArgument(u"source"_s, i18n("The source to install: brew (Homebrew)."));
    parseArguments(parser, arguments, i18n("Usage: zum source install [options] <source>"));
    checkSource(parser.positionalArguments());
    if (geteuid() != 0) {
        exitWithError(i18n("run it with sudo: sudo zum source install brew"));
    }

    Progress progress(u"brew"_s);
    Brew::InstallJob job;
    runJob(job, progress);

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
    if (!progress.logPath().isEmpty()) {
        std::puts(qPrintable(i18n("Installation log: %1", progress.logPath())));
    }
    std::puts("");
    // The color ends before the newline: a line the newline scrolls in would
    // take it.
    const bool isTerminal = Terminal::isTerminal(stdout);
    std::printf("%s%s%s\n", isTerminal ? "\x1b[1;32m" : "",
                qPrintable(i18n("Homebrew is ready for every user. Open a new terminal to start using brew.")), isTerminal ? "\x1b[0m" : "");
    return 0;
}
