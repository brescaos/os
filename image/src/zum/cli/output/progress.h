// How zum's jobs show on the terminal, and their log. On a terminal, one
// line per step: while it runs, a spinner, its time and the last lines its
// commands printed, in gray, under it (several jobs at once: each its own);
// then ✓ or ✗ and how long it took, unless finished steps are hidden
// (zum search: only its results stay). Elsewhere, only the finished steps. Everything the commands print goes to
// the log, the system journal, cleaned first (Terminal::cleanLine), as what
// shows on the terminal: it comes from the network.
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QStringList>
#include <QTimer>

#include <cstdio>
#include <functional>

class Job;

// line in the system journal, as zum's (syslog).
void writeToJournal(const QString &line);

// The command that shows this run's log: what zum wrote to the journal.
QString logCommand();

class Progress : public QObject
{
    Q_OBJECT

public:
    enum class FinishedSteps { Shown, Hidden };

    // screen is where it shows; writeToLog, where the log goes.
    explicit Progress(std::FILE *screen = stdout, const std::function<void(const QString &line)> &writeToLog = writeToJournal,
                      FinishedSteps finishedSteps = FinishedSteps::Shown);

    // Shows job's steps and logs what its commands print, until it finishes;
    // in the log, each line after "name: " if there's a name (jobs at once).
    void follow(Job &job, const QString &name = {});

    // The last lines job's commands printed, cleaned, on stderr.
    void showLastLines(const Job &job) const;

    // A warning of zum's, on stderr, between the steps.
    void showWarning(const QString &text);

private:
    struct FollowedJob {
        const Job *job;
        QString name;
        QStringList lastLines;
        // Empty while no step of its runs.
        QString runningStep;
        QElapsedTimer stepTimer;
    };

    FollowedJob &followed(const Job *job);
    void startStep(FollowedJob &followedJob, const QString &text);
    void finishStep(FollowedJob &followedJob, const QString &text, bool succeeded);
    void addLine(FollowedJob &followedJob, const QString &line);
    bool isAnyStepRunning() const;
    void draw();
    void clear();

    std::FILE *const m_screen;
    const bool m_isTerminal;
    const FinishedSteps m_finishedSteps;
    const std::function<void(const QString &line)> m_writeToLog;
    QList<FollowedJob> m_followedJobs;
    QTimer m_spinnerTimer;
    int m_spinnerFrame = 0;
    int m_drawnLines = 0;
};
