#include "progress.h"

#include "terminal.h"
#include "../lib/sources/brew/jobs/job.h"

#include <KLocalizedString>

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

// SUDO_UID or SUDO_GID, if sudo set it to a number.
std::optional<uint> sudoId(const char *variable)
{
    bool isNumber = false;
    const uint id = qEnvironmentVariable(variable).toUInt(&isNumber);
    return isNumber ? std::optional(id) : std::nullopt;
}

}

Progress::Progress(const QString &name, std::FILE *screen, const QString &logFolder)
    : m_screen(screen)
    , m_isTerminal(Terminal::isTerminal(screen))
    , m_log(u"%1/zum-%2-XXXXXX.log"_s.arg(logFolder, name))
{
    m_log.setAutoRemove(false);
    // Created exclusively, 0600; given to the administrator on what's open,
    // never by its path, which someone could replace in /tmp.
    if (m_log.open()) {
        const std::optional<uint> uid = sudoId("SUDO_UID");
        if (uid && fchown(m_log.handle(), *uid, sudoId("SUDO_GID").value_or(gid_t(-1))) != 0) {
            std::fprintf(stderr, "zum: %s\n", qPrintable(i18n("warning: %1", i18n("the log is root's only: %1", m_log.fileName()))));
        }
    }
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

QString Progress::logPath() const
{
    return m_log.isOpen() ? m_log.fileName() : QString();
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
    if (m_log.isOpen()) {
        m_log.write(line.toUtf8() + '\n');
        m_log.flush();
    }
    m_lastLines << Terminal::cleanLine(line);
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
