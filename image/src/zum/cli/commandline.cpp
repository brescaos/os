#include "commandline.h"

#include "progress.h"
#include "../lib/core/job.h"

#include <KLocalizedString>

#include <QCommandLineParser>
#include <QSocketNotifier>
#include <QStringList>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{

// QCommandLineParser's help starts with "Usage: <argv[0]> [options]", the
// same at every level: this one has the level's usage instead.
[[noreturn]] void exitWithHelp(const QCommandLineParser &parser, const QString &usage)
{
    const QString help = parser.helpText();
    std::fputs(qPrintable(usage + help.mid(help.indexOf(u'\n'))), stdout);
    std::exit(EXIT_SUCCESS);
}

// What a signal handler may do: write to a pipe, which the event loop reads.
int interruptionPipe[2] = {-1, -1};

void writeInterruption(int)
{
    const char interruption = 1;
    [[maybe_unused]] const ssize_t written = write(interruptionPipe[1], &interruption, 1);
}

}

void parseArguments(QCommandLineParser &parser, const QStringList &arguments, const QString &usage)
{
    // Not addHelpOption(): it also adds --help-all, which lists Qt's own
    // options, such as a debugger's, that zum doesn't take.
    const QCommandLineOption helpOption({u"h"_s, u"help"_s}, i18n("Displays this help."));
    parser.addOption(helpOption);
    if (!parser.parse(arguments)) {
        exitWithError(parser.errorText());
    }
    if (parser.isSet(helpOption)) {
        exitWithHelp(parser, usage);
    }
}

void exitWithError(const QString &message)
{
    std::fprintf(stderr, "zum: %s\n", qPrintable(message));
    std::exit(EXIT_FAILURE);
}

void runJob(Job &job, Progress &progress)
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
        std::fprintf(stderr, "%s\n", qPrintable(i18n("Its whole log: %1", logCommand())));
        std::exit(EXIT_FAILURE);
    }
}
