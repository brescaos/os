#include "install.h"

#include "info.h"
#include "../core/arguments.h"
#include "../core/error.h"
#include "../core/jobrunner.h"
#include "../core/lock.h"
#include "../core/privileges.h"
#include "../output/installjson.h"
#include "../output/packageinfoformat.h"
#include "../output/progress.h"
#include "../output/terminal.h"
#include "../../lib/sources/sources.h"

#include <KLocalizedString>

#include <QCommandLineParser>
#include <QDateTime>

#include <csignal>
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
    addSourceOptions(parser);
    const QCommandLineOption yesOption({u"y"_s, u"yes"_s}, i18n("Installs it without showing what it is or asking first."));
    parser.addOption(yesOption);
    addFormatOption(parser);
    parseArguments(parser, arguments, i18n("Usage: zum install [options] <name>"));
    const QString term = takeOnlyArgument(parser, i18n("missing name: what to install."));
    const QString format = formatAskedIn(parser);
    const bool isJson = format == u"json"_s;
    if (isJson && !parser.isSet(yesOption)) {
        throw ZumError{i18n("--format=json needs --yes: it can't ask.")};
    }
    if (isJson) {
        // zum-desktop may end while zum installs (a crash): zum then writes
        // to closed pipes, which fails instead of killing it, and the install
        // goes on to its end. A handler, not SIG_IGN, which the programs zum
        // runs would inherit.
        std::signal(SIGPIPE, [](int) {});
    }
    Package package;
    try {
        // It searches as the user who ran sudo.
        requireUserOrSudo();
        package = findPackage(term, u"zum install"_s, sourcesAskedIn(parser));
        const PackageInfo info = findInfo(package);
        if (info.isInstalled) {
            if (isJson) {
                writeInstalled(package, QDateTime::currentDateTimeUtc(), true);
            } else {
                std::printf("%s\n", qPrintable(i18n("%1 (%2) is already installed.", package.name, package.id)));
            }
            return 0;
        }
        if (!parser.isSet(yesOption)) {
            std::fputs(qPrintable(formatInfo(info, Terminal::isTerminal(stdout))), stdout);
            std::fputs("\n", stdout);
            if (!Terminal::isTerminal(stdin)) {
                throw ZumError{i18n("there's no terminal to ask on: run it with --yes to install it without asking.")};
            }
            const QString sourceName = Sources::find(package.source)->name();
            if (!Terminal::confirm(i18n("Install %1 (%2) with %3? [y/N]", package.name, package.id, sourceName))) {
                return 1;
            }
        }
        if (geteuid() != 0) {
            // sudo asks for the password; the zum it runs finds the package
            // again by its source and id, and doesn't ask again.
            runWithSudo({u"install"_s, u"--yes"_s, u"--format="_s + format, u"--"_s + package.source, u"--"_s, package.id});
        }

        // After asking: a question left open doesn't keep zum's timer waiting.
        acquireLock();
    } catch (const ZumError &error) {
        // No job, so no result: the JSON says why instead.
        if (isJson) {
            writeErrorBeforeJob(error.message);
        }
        throw;
    }

    // stdout is the JSON's: the steps go to stderr then.
    Progress progress(isJson ? stderr : stdout);
    const std::unique_ptr<Job> job = Sources::find(package.source)->createInstallJob(package);
    progress.follow(*job);
    if (!isJson) {
        runJobs({job.get()}, progress);
        return 0;
    }
    writeInstallProgress(*job);
    waitForJobs({job.get()});
    if (job->error() != 0) {
        writeInstallError(package, QDateTime::currentDateTimeUtc(), job->errorText());
    } else {
        writeInstalled(package, QDateTime::currentDateTimeUtc(), false);
    }
    throwIfAnyFailed({job.get()}, progress);
    return 0;
}
