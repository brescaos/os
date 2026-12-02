#include "commandline.h"

#include "../output/progress.h"
#include "../../lib/core/job.h"

#include <KLocalizedString>

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QEventLoop>
#include <QFile>
#include <QSocketNotifier>
#include <QStringList>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <sys/file.h>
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

void lockOrExit(const QString &lockPath)
{
    // Root's, 0600, in a folder only root writes to; never closed: the lock
    // goes when zum does.
    const int lock = open(QFile::encodeName(lockPath).constData(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (lock == -1) {
        exitWithError(i18n("%1 can't be opened: %2", lockPath, QString::fromLocal8Bit(std::strerror(errno))));
    }
    if (flock(lock, LOCK_EX | LOCK_NB) != 0) {
        exitWithError(i18n("zum is already running: try again when it finishes."));
    }
}

void waitForJobs(const QList<Job *> &jobs)
{
    // Cancelled, not killed: each stops what runs and undoes what it must.
    if (interruptionPipe[0] == -1 && pipe(interruptionPipe) != 0) {
        exitWithError(i18n("Ctrl+C can't be handled: %1", QString::fromLocal8Bit(std::strerror(errno))));
    }
    QSocketNotifier interruption(interruptionPipe[0], QSocketNotifier::Read);
    QObject::connect(&interruption, &QSocketNotifier::activated, [&jobs] {
        char interruption;
        [[maybe_unused]] const ssize_t read = ::read(interruptionPipe[0], &interruption, 1);
        for (Job *job : jobs) {
            job->cancel();
        }
    });
    std::signal(SIGINT, writeInterruption);
    std::signal(SIGTERM, writeInterruption);
    QEventLoop loop;
    qsizetype unfinishedCount = jobs.size();
    for (Job *job : jobs) {
        job->setAutoDelete(false);
        QObject::connect(job, &KJob::result, &loop, [&loop, &unfinishedCount] {
            if (--unfinishedCount == 0) {
                loop.quit();
            }
        });
    }
    for (Job *job : jobs) {
        job->start();
    }
    if (unfinishedCount > 0) {
        loop.exec();
    }
    std::signal(SIGINT, SIG_DFL);
    std::signal(SIGTERM, SIG_DFL);
}

void exitIfAnyFailed(const QList<Job *> &jobs, const Progress &progress)
{
    QStringList shownErrors;
    for (const Job *job : jobs) {
        if (job->error() == 0) {
            continue;
        }
        std::fputs("\n", stderr);
        progress.showLastLines(*job);
        // Cancelled, every job says so: once.
        if (!shownErrors.contains(job->errorText())) {
            std::fputs("\n", stderr);
            std::fprintf(stderr, "zum: %s\n", qPrintable(job->errorText()));
            shownErrors << job->errorText();
        }
    }
    if (!shownErrors.isEmpty()) {
        std::fprintf(stderr, "%s\n", qPrintable(i18n("Its whole log: %1", logCommand())));
        std::exit(EXIT_FAILURE);
    }
}

void runJobs(const QList<Job *> &jobs, Progress &progress)
{
    waitForJobs(jobs);
    exitIfAnyFailed(jobs, progress);
}

void runWithSudo(const QStringList &arguments)
{
    QList<QByteArray> encodedArguments{"/usr/bin/sudo", "--", QFile::encodeName(QCoreApplication::applicationFilePath())};
    for (const QString &argument : arguments) {
        encodedArguments << argument.toLocal8Bit();
    }
    QList<char *> argv;
    for (QByteArray &argument : encodedArguments) {
        argv << argument.data();
    }
    argv << nullptr;
    execv(argv.first(), argv.data());
    exitWithError(i18n("sudo couldn't be run: %1", QString::fromLocal8Bit(std::strerror(errno))));
}
