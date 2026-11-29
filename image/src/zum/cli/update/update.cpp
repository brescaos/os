#include "update.h"

#include "../commandline.h"
#include "../progress.h"
#include "../../lib/sources/brew/jobs/update.h"
#include "../../lib/sources/flatpak/jobs/update.h"

#include <KLocalizedString>

#include <QCommandLineParser>
#include <QFileInfo>

#include <unistd.h>

using namespace Qt::StringLiterals;

int runUpdate(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(
        i18n("Updates the catalogs of the sources of software, at once. Without options, every source's: Homebrew's if it's installed."));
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
    lockOrExit();
    const bool isEverySource = !parser.isSet(brewOption) && !parser.isSet(flatpakOption);

    Progress progress;
    QList<Job *> jobs;
    Brew::UpdateJob brewJob;
    // Without options, only if there's a Homebrew to update. Root only looks
    // at what's inside: it's linuxbrew's.
    if (parser.isSet(brewOption) || (isEverySource && QFileInfo::exists(Brew::Paths().brew()))) {
        progress.follow(brewJob, u"brew"_s);
        jobs << &brewJob;
    }
    Flatpak::UpdateJob flatpakJob;
    if (parser.isSet(flatpakOption) || isEverySource) {
        progress.follow(flatpakJob, u"flatpak"_s);
        jobs << &flatpakJob;
    }
    runJobs(jobs, progress);
    return 0;
}
