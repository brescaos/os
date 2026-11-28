#include "install.h"

#include "../../commandline.h"
#include "../../../lib/sources/brew/jobs/install.h"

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

    const QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.isEmpty()) {
        exitWithError(i18n("missing source. Sources: %1", u"brew"_s));
    }
    if (positionalArguments.size() > 1) {
        exitWithError(i18n("unexpected argument: %1", positionalArguments.at(1)));
    }
    const QString &source = positionalArguments.first();
    if (source != u"brew"_s) {
        exitWithError(i18n("unknown source: %1. Sources: %2", source, u"brew"_s));
    }
    if (geteuid() != 0) {
        exitWithError(i18n("run it with sudo: sudo zum source install brew"));
    }

    // For now one line per step; what the commands print isn't shown yet.
    Brew::InstallJob job;
    job.setAutoDelete(false);
    QObject::connect(&job, &Brew::InstallJob::stepFinished, [](const QString &text, bool succeeded) {
        std::printf("  %s %s\n", succeeded ? "✓" : "✗", qPrintable(text));
    });
    QObject::connect(&job, &Brew::InstallJob::warning, [](const QString &text) {
        std::fprintf(stderr, "zum: %s\n", qPrintable(i18n("warning: %1", text)));
    });
    if (!job.exec()) {
        exitWithError(job.errorText());
    }
    return 0;
}
