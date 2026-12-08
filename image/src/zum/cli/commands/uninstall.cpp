#include "uninstall.h"

#include "info.h"
#include "../core/arguments.h"
#include "../core/error.h"
#include "../core/jobrunner.h"
#include "../core/lock.h"
#include "../core/privileges.h"
#include "../core/sources.h"
#include "../output/installjson.h"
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

namespace
{

// The installed package called term, among what the sources asked for (every
// installed one if none is) have installed: not what their catalogs have,
// which may no longer have it. Throws ZumError as choosePackage() does.
Package findInstalledPackage(const QString &term, const QList<const Source *> &askedSources)
{
    // Disabled sources too: what's installed from one is still removed.
    QList<const Source *> sources;
    for (const Source *source : askedSources.isEmpty() ? Sources::all() : askedSources) {
        if (source->isInstalled()) {
            sources << source;
        } else if (!askedSources.isEmpty()) {
            throw ZumError{notInstalledError(*source)};
        }
    }

    // The steps go to stderr, and go.
    Progress progress(stderr, writeToJournal, Progress::FinishedSteps::Hidden);
    const auto listJobs = createJobs<ListInstalledJob>(sources, progress, [](const Source &source) {
        return source.createListInstalledJob();
    });
    runJobs(jobList(listJobs), progress);

    QList<Package> packages;
    for (const std::unique_ptr<ListInstalledJob> &job : listJobs) {
        packages << job->packages();
    }
    return choosePackage(term, u"zum uninstall"_s, packages, i18n("nothing installed is called \"%1\".", term));
}

}

int runUninstall(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(
        i18n("Removes an installed package, found by its id or its name as zum info finds it, with its source, then what "
             "nothing uses any more. It removes as root: without sudo, it asks for your password first."));
    parser.addPositionalArgument(u"name"_s, i18n("The package's id or name."));
    addSourceOptions(parser);
    const QCommandLineOption yesOption({u"y"_s, u"yes"_s}, i18n("Removes it without asking first."));
    parser.addOption(yesOption);
    addFormatOption(parser);
    parseArguments(parser, arguments, i18n("Usage: zum uninstall [options] <name>"));
    const QString term = takeOnlyArgument(parser, i18n("missing name: what to remove."));
    const QString format = formatAskedIn(parser);
    const bool isJson = format == u"json"_s;
    if (isJson && !parser.isSet(yesOption)) {
        throw ZumError{i18n("--format=json needs --yes: it can't ask.")};
    }
    if (isJson) {
        // As install's: if zum-desktop ends while zum removes, the removal
        // goes on to its end.
        std::signal(SIGPIPE, [](int) {});
    }
    Package package;
    try {
        // It lists as the user who ran sudo.
        requireUserOrSudo();
        package = findInstalledPackage(term, sourcesAskedIn(parser));
        if (!parser.isSet(yesOption)) {
            if (!Terminal::isTerminal(stdin)) {
                throw ZumError{i18n("there's no terminal to ask on: run it with --yes to remove it without asking.")};
            }
            const QString sourceName = Sources::find(package.source)->name();
            if (!Terminal::confirm(i18n("Remove %1 (%2) with %3? [y/N]", package.name, package.id, sourceName))) {
                return 1;
            }
        }
        if (geteuid() != 0) {
            // sudo asks for the password; the zum it runs finds the package
            // again by its source and id, and doesn't ask again.
            runWithSudo({u"uninstall"_s, u"--yes"_s, u"--format="_s + format, u"--"_s + package.source, u"--"_s, package.id});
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
    const std::unique_ptr<Job> job = Sources::find(package.source)->createUninstallJob(package);
    progress.follow(*job);
    if (!isJson) {
        runJobs({job.get()}, progress);
        return 0;
    }
    writeUninstallProgress(*job);
    waitForJobs({job.get()});
    if (job->error() != 0) {
        writeUninstallError(package, QDateTime::currentDateTimeUtc(), job->errorText());
    } else {
        writeUninstalled(package, QDateTime::currentDateTimeUtc());
    }
    throwIfAnyFailed({job.get()}, progress);
    return 0;
}
