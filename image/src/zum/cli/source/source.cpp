#include "source.h"

#include "../commandline.h"
#include "../progress.h"
#include "../../lib/sources/brew/jobs/job.h"
#include "install/install.h"
#include "uninstall/uninstall.h"

#include <KLocalizedString>

#include <QCommandLineParser>
#include <QSocketNotifier>

#include <csignal>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{

// What a signal handler may do: write to a pipe, which the event loop reads.
int interruptionPipe[2] = {-1, -1};

void writeInterruption(int)
{
    const char interruption = 1;
    [[maybe_unused]] const ssize_t written = write(interruptionPipe[1], &interruption, 1);
}

}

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

void runJob(Brew::Job &job, Progress &progress)
{
    job.setAutoDelete(false);
    progress.follow(job);
    // Cancelled, not killed: it stops what runs and undoes what it must.
    if (interruptionPipe[0] == -1 && pipe(interruptionPipe) != 0) {
        exitWithError(i18n("Ctrl+C can't be handled: %1", QString::fromLocal8Bit(std::strerror(errno))));
    }
    QSocketNotifier interruption(interruptionPipe[0], QSocketNotifier::Read);
    QObject::connect(&interruption, &QSocketNotifier::activated, &job, [&job] {
        char interruption;
        [[maybe_unused]] const ssize_t read = ::read(interruptionPipe[0], &interruption, 1);
        job.cancel();
    });
    std::signal(SIGINT, writeInterruption);
    std::signal(SIGTERM, writeInterruption);
    const bool succeeded = job.exec();
    std::signal(SIGINT, SIG_DFL);
    std::signal(SIGTERM, SIG_DFL);
    if (!succeeded) {
        std::fputs("\n", stderr);
        progress.showLastLines();
        std::fputs("\n", stderr);
        std::fprintf(stderr, "zum: %s\n", qPrintable(job.errorText()));
        if (!progress.logPath().isEmpty()) {
            std::fprintf(stderr, "%s\n", qPrintable(i18n("Its whole log: %1", progress.logPath())));
        }
        std::exit(EXIT_FAILURE);
    }
}
