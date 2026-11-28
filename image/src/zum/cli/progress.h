// How a job of Homebrew's shows on the terminal, and its log. On a
// terminal, one line per step: while it runs, a spinner, its time and the
// last lines its commands printed, in gray; then ✓ or ✗ and how long it took.
// Elsewhere, only the finished steps. Everything the commands print goes to
// the log, as they print it; what shows on the terminal is cleaned first
// (Terminal::cleanLine): it comes from the network.
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QStringList>
#include <QTemporaryFile>
#include <QTimer>

#include <cstdio>

namespace Brew
{
class Job;
}

class Progress : public QObject
{
    Q_OBJECT

public:
    // The log is <logFolder>/zum-<name>-<random>.log, the administrator's who
    // ran sudo (SUDO_UID and SUDO_GID), only they can read it. screen is
    // where it shows.
    explicit Progress(const QString &name, std::FILE *screen = stdout, const QString &logFolder = QStringLiteral("/tmp"));

    // Shows job's steps and logs what its commands print, until it finishes.
    void follow(Brew::Job &job);

    QString logPath() const;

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
    QTemporaryFile m_log;
    QStringList m_lastLines;
    QString m_runningStep;
    QElapsedTimer m_stepTimer;
    QTimer m_spinnerTimer;
    int m_spinnerFrame = 0;
    int m_drawnLines = 0;
};
