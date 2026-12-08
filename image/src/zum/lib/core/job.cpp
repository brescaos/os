#include "job.h"

#include "command.h"

#include <KLocalizedString>

Job::Job(QObject *parent)
    : KJob(parent)
{
}

void Job::cancel()
{
    if (m_isCancelled || m_isFinishing) {
        return;
    }
    m_isCancelled = true;
    // A step as root takes no time: the job ends when it does. One in a unit
    // ends when its unit stops; one as the user, when it's terminated.
    if (m_runningCommand) {
        m_runningCommand->stop();
    }
}

void Job::run(Command *command, const std::function<void(bool succeeded, const QString &printed)> &next)
{
    connect(command, &Command::output, this, &Job::output);
    runCommand(command, next);
}

void Job::run(const QString &program, const QStringList &arguments,
              const std::function<void(bool succeeded, const QString &printed)> &next)
{
    run(Command::asRoot(program, arguments, this), next);
}

void Job::query(const QString &program, const QStringList &arguments,
                const std::function<void(bool succeeded, const QString &printed)> &next)
{
    runCommand(Command::asRoot(program, arguments, this), next);
}

void Job::runCommand(Command *command, const std::function<void(bool succeeded, const QString &printed)> &next)
{
    m_runningCommand = command;
    connect(command, &Command::finished, this, [this, command, next](bool succeeded) {
        if (m_isCancelled && !m_isFinishing) {
            fail(i18n("cancelled."), KilledJobError);
            return;
        }
        next(succeeded, command->printed());
    });
    command->start();
}

void Job::fail(const QString &errorText, int error)
{
    m_isFinishing = true;
    undo([this, errorText, error] {
        setError(error);
        setErrorText(errorText);
        emitResult();
    });
}

void Job::succeed()
{
    m_isFinishing = true;
    emitResult();
}

void Job::undo(const std::function<void()> &done)
{
    done();
}
