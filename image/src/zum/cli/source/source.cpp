#include "source.h"

#include "../commandline.h"
#include "../../lib/sources/brew/jobs/job.h"
#include "install/install.h"
#include "uninstall/uninstall.h"

#include <KLocalizedString>

#include <QCommandLineParser>

#include <cstdio>

using namespace Qt::StringLiterals;

int runSource(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("Manages the sources of software."));
    parser.addPositionalArgument(u"install"_s, i18n("Installs a source: zum source install --help."));
    parser.addPositionalArgument(u"uninstall"_s, i18n("Removes a source: zum source uninstall --help."));
    // What follows the command is the command's, its options too.
    parser.setOptionsAfterPositionalArgumentsMode(QCommandLineParser::ParseAsPositionalArguments);
    parseArguments(parser, arguments, i18n("Usage: zum source [options] <command>"));

    const QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.isEmpty()) {
        exitWithError(i18n("missing command: run '%1 --help' to see them.", u"zum source"_s));
    }
    const QString &command = positionalArguments.first();
    if (command == u"install"_s) {
        return runSourceInstall(positionalArguments);
    }
    if (command == u"uninstall"_s) {
        return runSourceUninstall(positionalArguments);
    }
    exitWithError(i18n("unknown command: %1. Commands: %2", command, u"install, uninstall"_s));
}

void checkSource(const QStringList &positionalArguments)
{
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
}

int runJob(Brew::Job &job)
{
    job.setAutoDelete(false);
    QObject::connect(&job, &Brew::Job::stepFinished, [](const QString &text, bool succeeded) {
        std::printf("  %s %s\n", succeeded ? "✓" : "✗", qPrintable(text));
    });
    QObject::connect(&job, &Brew::Job::warning, [](const QString &text) {
        std::fprintf(stderr, "zum: %s\n", qPrintable(i18n("warning: %1", text)));
    });
    if (!job.exec()) {
        exitWithError(job.errorText());
    }
    return 0;
}
