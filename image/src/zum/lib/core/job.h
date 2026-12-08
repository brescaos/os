// What every job of zum's shares: its steps' signals, running its commands
// (command.h), cancelling and undoing. Run as root, but searches
// (../jobs/searchjob.h), as the user.
#pragma once

#include <KJob>

#include <QPointer>
#include <QStringList>

#include <functional>

class Command;

class Job : public KJob
{
    Q_OBJECT

public:
    // Stops the running step, and finishes with KilledJobError, after what
    // the job undoes then. Not kill(): that takes time.
    void cancel();

Q_SIGNALS:
    // A step that shows: what it's doing while it runs, then what it did, or
    // the same text with succeeded false.
    void stepStarted(const QString &text);
    void stepFinished(const QString &text, bool succeeded);
    // Something to look at that isn't a failure.
    void warning(const QString &text);
    // Every line the commands print, as they print it.
    void output(const QString &line);

protected:
    explicit Job(QObject *parent);

    // Runs command, its output the job's, then next with whether it exited
    // with 0 and what it printed; or ends the job if it was cancelled.
    void run(Command *command, const std::function<void(bool succeeded, const QString &printed)> &next);
    // The same with program as root (Command::asRoot).
    void run(const QString &program, const QStringList &arguments,
             const std::function<void(bool succeeded, const QString &printed)> &next);
    // The same for a lookup as root (getent, findmnt), whose output is only
    // data for the job: not its output, so not in the log.
    void query(const QString &program, const QStringList &arguments,
               const std::function<void(bool succeeded, const QString &printed)> &next);

    // Ends the job with errorText, after undo().
    void fail(const QString &errorText, int error = UserDefinedError);
    // Ends the job, successfully.
    void succeed();
    // What a failing job undoes first, then done; nothing by default. Its
    // steps aren't cancelled: the job is already ending.
    virtual void undo(const std::function<void()> &done);

private:
    // Runs command, then next, its output not the job's.
    void runCommand(Command *command, const std::function<void(bool succeeded, const QString &printed)> &next);

    // What cancel() stops.
    QPointer<Command> m_runningCommand;
    bool m_isCancelled = false;
    // Its result on the way: what's cancelled or fails from then on is
    // undo()'s, and doesn't end it again.
    bool m_isFinishing = false;
};
