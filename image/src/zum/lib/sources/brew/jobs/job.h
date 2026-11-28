// What every job of Homebrew's shares: its steps' signals, running them as
// root or sandboxed (../command.h), cancelling, finding linuxbrew. Run as
// root.
#pragma once

#include "../checks.h"
#include "../paths.h"

#include <KJob>

#include <QPointer>
#include <QStringList>

#include <functional>
#include <optional>

namespace Brew
{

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
    // Its sandboxed steps run in units named <unitPrefix>-<pid>-<n>.
    Job(const Paths &paths, const QString &unitPrefix, QObject *parent);

    // Runs command, its output the job's, then next with whether it exited
    // with 0 and what it printed; or ends the job if it was cancelled.
    void run(Command *command, const std::function<void(bool succeeded, const QString &printed)> &next);
    // The same with program as root (Command::asRoot).
    void run(const QString &program, const QStringList &arguments,
             const std::function<void(bool succeeded, const QString &printed)> &next);
    // The same with program as linuxbrew, sandboxed, in a unit of its own.
    void runSandboxed(const QString &program, const QStringList &arguments, const QStringList &environment,
                      const std::function<void(bool succeeded)> &next);

    // Looks linuxbrew up, then next with it, or with nothing if there's
    // none; fails the job if it isn't zum's (checks.h).
    void findAccount(const std::function<void(std::optional<Account>)> &next);

    // Ends the job with errorText, after undo().
    void fail(const QString &errorText, int error = UserDefinedError);
    // Ends the job, successfully.
    void succeed();
    // What a failing job undoes first, then done; nothing by default. Its
    // steps aren't cancelled: the job is already ending.
    virtual void undo(const std::function<void()> &done);

    const Paths m_paths;

private:
    const QString m_unitPrefix;
    // What cancel() stops.
    QPointer<Command> m_runningCommand;
    int m_unitCount = 0;
    bool m_isCancelled = false;
    // Its result on the way: what's cancelled or fails from then on is
    // undo()'s, and doesn't end it again.
    bool m_isFinishing = false;
};

}
