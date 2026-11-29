// How a job of Homebrew's shows on the terminal, and its log. On a
// terminal, one line per step: while it runs, a spinner, its time and the
// last lines its commands printed, in gray; then ✓ or ✗ and how long it took.
// Elsewhere, only the finished steps. Everything the commands print goes to
// the log, the system journal, cleaned first (Terminal::cleanLine), as what
// shows on the terminal: it comes from the network.
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QStringList>
#include <QTimer>

#include <cstdio>
#include <functional>

namespace Brew
{
class Job;
}

// line in the system journal, as zum's (syslog).
void writeToJournal(const QString &line);

// The command that shows this run's log: what zum wrote to the journal.
QString logCommand();

class Progress : public QObject
{
    Q_OBJECT

public:
    // screen is where it shows; writeToLog, where the log goes.
    explicit Progress(std::FILE *screen = stdout, const std::function<void(const QString &line)> &writeToLog = writeToJournal);

    // Shows job's steps and logs what its commands print, until it finishes.
    void follow(Brew::Job &job);

    // The last lines the commands printed, cleaned, on stderr.
    void showLastLines() const;

    // A warning of zum's, on stderr, between the steps.
    void showWarning(const QString &text);

private:
    void startStep(const QString &text);
    void finishStep(const QString &text, bool succeeded);
    void addLine(const QString &line);
    void draw();
    void clear();

    std::FILE *const m_screen;
    const bool m_isTerminal;
    const std::function<void(const QString &line)> m_writeToLog;
    QStringList m_lastLines;
    QString m_runningStep;
    QElapsedTimer m_stepTimer;
    QTimer m_spinnerTimer;
    int m_spinnerFrame = 0;
    int m_drawnLines = 0;
};
