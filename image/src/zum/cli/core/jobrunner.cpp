#include "jobrunner.h"

#include "error.h"
#include "../output/progress.h"
#include "../../lib/core/job.h"

#include <KLocalizedString>

#include <QEventLoop>
#include <QSocketNotifier>
#include <QStringList>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <unistd.h>

namespace
{

// What a signal handler may do: write to a pipe, which the event loop reads.
int interruptionPipe[2] = {-1, -1};

void writeInterruption(int)
{
    const char interruption = 1;
    [[maybe_unused]] const ssize_t written = write(interruptionPipe[1], &interruption, 1);
}

// While it lives, Ctrl+C (SIGINT) and SIGTERM cancel jobs instead of ending
// zum: cancelled, not killed, each stops what runs and undoes what it must.
class Interruption
{
public:
    explicit Interruption(const QList<Job *> &jobs)
        : m_notifier(interruptionPipe[0], QSocketNotifier::Read)
    {
        QObject::connect(&m_notifier, &QSocketNotifier::activated, [jobs] {
            char interruption;
            [[maybe_unused]] const ssize_t read = ::read(interruptionPipe[0], &interruption, 1);
            for (Job *job : jobs) {
                job->cancel();
            }
        });
        std::signal(SIGINT, writeInterruption);
        std::signal(SIGTERM, writeInterruption);
    }

    ~Interruption()
    {
        std::signal(SIGINT, SIG_DFL);
        std::signal(SIGTERM, SIG_DFL);
    }

    Interruption(const Interruption &) = delete;
    Interruption &operator=(const Interruption &) = delete;

private:
    QSocketNotifier m_notifier;
};

}

void waitForJobs(const QList<Job *> &jobs)
{
    if (interruptionPipe[0] == -1 && pipe(interruptionPipe) != 0) {
        throw ZumError{i18n("Ctrl+C can't be handled: %1", QString::fromLocal8Bit(std::strerror(errno)))};
    }
    const Interruption interruption(jobs);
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
}

void throwIfAnyFailed(const QList<Job *> &jobs, const Progress &progress)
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
        throw ZumError{.message = shownErrors.join(u'\n'), .isAlreadyShown = true};
    }
}

void runJobs(const QList<Job *> &jobs, const Progress &progress)
{
    waitForJobs(jobs);
    throwIfAnyFailed(jobs, progress);
}
