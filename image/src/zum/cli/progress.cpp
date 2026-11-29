#include "progress.h"

#include "terminal.h"
#include "../lib/sources/brew/jobs/job.h"

#include <KLocalizedString>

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

Progress::Progress(std::FILE *screen, const std::function<void(const QString &line)> &writeToLog)
    : m_screen(screen)
    , m_isTerminal(Terminal::isTerminal(screen))
    , m_writeToLog(writeToLog)
{
    m_spinnerTimer.setInterval(100);
    connect(&m_spinnerTimer, &QTimer::timeout, this, &Progress::draw);
}

void Progress::follow(Brew::Job &job)
{
    connect(&job, &Brew::Job::stepStarted, this, &Progress::startStep);
    connect(&job, &Brew::Job::stepFinished, this, &Progress::finishStep);
    connect(&job, &Brew::Job::warning, this, &Progress::showWarning);
    connect(&job, &Brew::Job::output, this, &Progress::addLine);
}

void Progress::showLastLines() const
{
    for (const QString &line : m_lastLines) {
        std::fprintf(stderr, "%s\n", qPrintable(line));
    }
}

void Progress::showWarning(const QString &text)
{
    clear();
    std::fprintf(stderr, "zum: %s\n", qPrintable(i18n("warning: %1", text)));
}

void Progress::startStep(const QString &text)
{
    m_runningStep = text;
    m_stepTimer.start();
    if (m_isTerminal) {
        draw();
        m_spinnerTimer.start();
    }
}

void Progress::finishStep(const QString &text, bool succeeded)
{
    m_spinnerTimer.stop();
    clear();
    const bool canShowUnicode = Terminal::canShowUnicode();
    const char *symbol = succeeded ? (canShowUnicode ? "✓" : "[ok]") : (canShowUnicode ? "✗" : "[x]");
    const char *color = !m_isTerminal ? "" : succeeded ? "\x1b[1;32m" : "\x1b[1;31m";
    const char *reset = m_isTerminal ? "\x1b[0m" : "";
    // A step that finished without starting (Homebrew already installed)
    // took no time.
    const QString elapsed = m_runningStep.isEmpty() ? QString() : u" ("_s + formatElapsed(m_stepTimer.elapsed()) + u')';
    std::fprintf(m_screen, "  %s%s%s %s%s\n", color, symbol, reset, qPrintable(text), succeeded ? qPrintable(elapsed) : "");
    std::fflush(m_screen);
    m_runningStep.clear();
}

void Progress::addLine(const QString &line)
{
    const QString cleanLine = Terminal::cleanLine(line);
    m_writeToLog(cleanLine);
    m_lastLines << cleanLine;
    if (m_lastLines.size() > keptLineCount) {
        m_lastLines.removeFirst();
    }
}

void Progress::draw()
{
    static const QStringList unicodeFrames{u"⠋"_s, u"⠙"_s, u"⠹"_s, u"⠸"_s, u"⠼"_s, u"⠴"_s, u"⠦"_s, u"⠧"_s, u"⠇"_s, u"⠏"_s};
    static const QStringList asciiFrames{u"|"_s, u"/"_s, u"-"_s, u"\\"_s};
    const QStringList &frames = Terminal::canShowUnicode() ? unicodeFrames : asciiFrames;
    // Every line within the terminal's width: one that wrapped would take
    // two rows, and redrawing would leave one behind.
    const int width = Terminal::columns(m_screen);
    QString screen;
    if (m_drawnLines > 0) {
        screen += u"\r\x1b[%1A"_s.arg(m_drawnLines);
    }
    screen += u"\r\x1b[K  %1 %2 %3\n"_s.arg(frames.at(m_spinnerFrame++ % frames.size()), fit(m_runningStep, width - 13),
                                           formatElapsed(m_stepTimer.elapsed()));
    const QStringList shownLines = m_lastLines.mid(qMax(m_lastLines.size() - shownLineCount, 0));
    for (const QString &line : shownLines) {
        screen += u"\r\x1b[K\x1b[90m    %1\x1b[0m\n"_s.arg(fit(line, width - 5));
    }
    screen += u"\x1b[J"_s;
    std::fputs(qPrintable(screen), m_screen);
    std::fflush(m_screen);
    m_drawnLines = 1 + shownLines.size();
}

void Progress::clear()
{
    if (m_drawnLines > 0) {
        std::fprintf(m_screen, "\r\x1b[%dA\x1b[J", m_drawnLines);
        m_drawnLines = 0;
    }
}
