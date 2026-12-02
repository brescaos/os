#include "update.h"

#include "../core/commandline.h"
#include "../core/sources.h"
#include "../output/progress.h"

#include <KLocalizedString>

#include <QCommandLineParser>

#include <cstdio>
#include <unistd.h>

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
        exitWithError(i18n("unexpected argument: %1", parser.positionalArguments().first()));
    }
    if (geteuid() != 0) {
        exitWithError(i18n("run it with sudo: sudo zum update"));
    }
    const QList<const Source *> sources = usedSourcesOrExit(sourcesAskedIn(parser));
    if (sources.isEmpty()) {
        // Not an error: zum's timer runs it whatever is enabled.
        std::puts(qPrintable(i18n("Every source is disabled: nothing to update.")));
        return 0;
    }
    lockOrExit();

    Progress progress;
    const auto updateJobs = createJobs<Job>(sources, progress, [](const Source &source) {
        return source.createUpdateJob();
    });
    runJobs(jobList(updateJobs), progress);
    return 0;
}
