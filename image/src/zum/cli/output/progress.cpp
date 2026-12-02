#include "progress.h"

#include "terminal.h"
#include "../../lib/core/job.h"

#include <KLocalizedString>

#include <algorithm>
#include <syslog.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{

// How many of the last lines show under a running step, and on a failure.
const int shownLineCount = 5;
const int keptLineCount = 20;

// m:ss.
QString formatElapsed(qint64 milliseconds)
{
    const qint64 seconds = milliseconds / 1000;
    return u"%1:%2"_s.arg(seconds / 60).arg(seconds % 60, 2, 10, u'0');
}

// text, cut to fit width characters.
QString fit(const QString &text, int width)
{
    return text.size() <= width ? text : text.left(qMax(width - 3, 1)) + u"..."_s;
}

}

void writeToJournal(const QString &line)
{
    syslog(LOG_INFO, "%s", line.toUtf8().constData());
}

// journald marks each line with the process that wrote it.
QString logCommand()
{
    return u"journalctl -b _PID=%1"_s.arg(getpid());
}

Progress::Progress(std::FILE *screen, const std::function<void(const QString &line)> &writeToLog, FinishedSteps finishedSteps)
    : m_screen(screen)
    , m_isTerminal(Terminal::isTerminal(screen))
    , m_finishedSteps(finishedSteps)
    , m_writeToLog(writeToLog)
{
    m_spinnerTimer.setInterval(100);
    connect(&m_spinnerTimer, &QTimer::timeout, this, &Progress::draw);
}

void Progress::follow(Job &job, const QString &name)
{
    m_followedJobs.append({.job = &job, .name = name, .lastLines = {}, .runningStep = {}, .stepTimer = {}});
    const Job *followedJob = &job;
    connect(&job, &Job::stepStarted, this, [this, followedJob](const QString &text) {
        startStep(followed(followedJob), text);
    });
    connect(&job, &Job::stepFinished, this, [this, followedJob](const QString &text, bool succeeded) {
        finishStep(followed(followedJob), text, succeeded);
    });
    connect(&job, &Job::warning, this, &Progress::showWarning);
    connect(&job, &Job::output, this, [this, followedJob](const QString &line) {
        addLine(followed(followedJob), line);
    });
}

void Progress::showLastLines(const Job &job) const
{
    for (const FollowedJob &followedJob : m_followedJobs) {
        if (followedJob.job == &job) {
            for (const QString &line : followedJob.lastLines) {
                std::fprintf(stderr, "%s\n", qPrintable(line));
            }
        }
    }
}

void Progress::showWarning(const QString &text)
{
    clear();
    std::fprintf(stderr, "zum: %s\n", qPrintable(i18n("warning: %1", text)));
}

Progress::FollowedJob &Progress::followed(const Job *job)
{
    return *std::find_if(m_followedJobs.begin(), m_followedJobs.end(), [job](const FollowedJob &followedJob) {
        return followedJob.job == job;
    });
}

void Progress::startStep(FollowedJob &followedJob, const QString &text)
{
    followedJob.runningStep = text;
    followedJob.stepTimer.start();
    if (m_isTerminal) {
        draw();
        m_spinnerTimer.start();
    }
}

void Progress::finishStep(FollowedJob &followedJob, const QString &text, bool succeeded)
{
    clear();
    if (m_finishedSteps == FinishedSteps::Shown) {
        const bool canShowUnicode = Terminal::canShowUnicode();
        const char *symbol = succeeded ? (canShowUnicode ? "✓" : "[ok]") : (canShowUnicode ? "✗" : "[x]");
        const char *color = !m_isTerminal ? "" : succeeded ? "\x1b[1;32m" : "\x1b[1;31m";
        const char *reset = m_isTerminal ? "\x1b[0m" : "";
        // A step that finished without starting (Homebrew already installed)
        // took no time.
        const QString elapsed =
            followedJob.runningStep.isEmpty() ? QString() : u" ("_s + formatElapsed(followedJob.stepTimer.elapsed()) + u')';
        std::fprintf(m_screen, "  %s%s%s %s%s\n", color, symbol, reset, qPrintable(text), succeeded ? qPrintable(elapsed) : "");
        std::fflush(m_screen);
    }
    followedJob.runningStep.clear();
    // The other jobs' steps go on under it.
    if (!isAnyStepRunning()) {
        m_spinnerTimer.stop();
    } else if (m_isTerminal) {
        draw();
    }
}

void Progress::addLine(FollowedJob &followedJob, const QString &line)
{
    const QString cleanLine = Terminal::cleanLine(line);
    m_writeToLog(followedJob.name.isEmpty() ? cleanLine : followedJob.name + u": "_s + cleanLine);
    followedJob.lastLines << cleanLine;
    if (followedJob.lastLines.size() > keptLineCount) {
        followedJob.lastLines.removeFirst();
    }
}

bool Progress::isAnyStepRunning() const
{
    return std::any_of(m_followedJobs.begin(), m_followedJobs.end(), [](const FollowedJob &followedJob) {
        return !followedJob.runningStep.isEmpty();
    });
}

void Progress::draw()
{
    static const QStringList unicodeFrames{u"⠋"_s, u"⠙"_s, u"⠹"_s, u"⠸"_s, u"⠼"_s, u"⠴"_s, u"⠦"_s, u"⠧"_s, u"⠇"_s, u"⠏"_s};
    static const QStringList asciiFrames{u"|"_s, u"/"_s, u"-"_s, u"\\"_s};
    const QStringList &frames = Terminal::canShowUnicode() ? unicodeFrames : asciiFrames;
    const QString &frame = frames.at(m_spinnerFrame++ % frames.size());
    // Every line within the terminal's width: one that wrapped would take
    // two rows, and redrawing would leave one behind.
    const int width = Terminal::columns(m_screen);
    QString screen;
    if (m_drawnLines > 0) {
        screen += u"\r\x1b[%1A"_s.arg(m_drawnLines);
    }
    int drawnLines = 0;
    for (const FollowedJob &followedJob : m_followedJobs) {
        if (followedJob.runningStep.isEmpty()) {
            continue;
        }
        screen += u"\r\x1b[K  %1 %2 %3\n"_s.arg(frame, fit(followedJob.runningStep, width - 13),
                                               formatElapsed(followedJob.stepTimer.elapsed()));
        const QStringList shownLines = followedJob.lastLines.mid(qMax(followedJob.lastLines.size() - shownLineCount, 0));
        for (const QString &line : shownLines) {
            screen += u"\r\x1b[K\x1b[90m    %1\x1b[0m\n"_s.arg(fit(line, width - 5));
        }
        drawnLines += 1 + shownLines.size();
    }
    screen += u"\x1b[J"_s;
    std::fputs(qPrintable(screen), m_screen);
    std::fflush(m_screen);
    m_drawnLines = drawnLines;
}

void Progress::clear()
{
    if (m_drawnLines > 0) {
        std::fprintf(m_screen, "\r\x1b[%dA\x1b[J", m_drawnLines);
        m_drawnLines = 0;
    }
}
