#include "update.h"

#include "../core/arguments.h"
#include "../core/error.h"
#include "../core/jobrunner.h"
#include "../core/lock.h"
#include "../core/privileges.h"
#include "../core/sources.h"
#include "../output/progress.h"

#include <KLocalizedString>

#include <QCommandLineParser>

#include <cstdio>

using namespace Qt::StringLiterals;

int runUpdate(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(
        i18n("Updates the catalogs of the sources of software, at once. Without options, every enabled source's: Homebrew's if "
             "it's installed."));
    const QCommandLineOption brewOption(u"brew"_s, i18n("Homebrew's catalog (brew update)."));
    const QCommandLineOption flatpakOption(u"flatpak"_s, i18n("Flatpak's catalog (flatpak update --appstream)."));
    parser.addOptions({brewOption, flatpakOption});
    parseArguments(parser, arguments, i18n("Usage: zum update [options]"));
    if (!parser.positionalArguments().isEmpty()) {
        throw ZumError{i18n("unexpected argument: %1", parser.positionalArguments().first())};
    }
    requireRoot(i18n("run it with sudo: sudo zum update"));
    // Before looking at the sources: while it waits, another zum may change
    // them (sudo zum source uninstall brew).
    acquireLock();
    const QList<const Source *> sources = usedSources(sourcesAskedIn(parser));
    if (sources.isEmpty()) {
        // Not an error: zum's timer runs it whatever is enabled.
        std::puts(qPrintable(i18n("Every source is disabled: nothing to update.")));
        return 0;
    }

    Progress progress;
    const auto updateJobs = createJobs<Job>(sources, progress, [](const Source &source) {
        return source.createUpdateJob();
    });
    runJobs(jobList(updateJobs), progress);
    return 0;
}
