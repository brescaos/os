#include "job.h"

#include "../command.h"

#include <KLocalizedString>

#include <QCoreApplication>

using namespace Qt::StringLiterals;

namespace Brew
{

Job::Job(const Paths &paths, const QString &unitPrefix, QObject *parent)
    : KJob(parent)
    , m_paths(paths)
    , m_unitPrefix(unitPrefix)
{
}

void Job::cancel()
{
    if (m_isCancelled || m_isFinishing) {
        return;
    }
    m_isCancelled = true;
    // A step as root takes no time: the job ends when it does. A sandboxed
    // one ends when its unit stops.
    if (m_runningCommand) {
        m_runningCommand->stop();
    }
}

void Job::run(Command *command, const std::function<void(bool succeeded, const QString &printed)> &next)
{
    m_runningCommand = command;
    connect(command, &Command::output, this, &Job::output);
    connect(command, &Command::finished, this, [this, command, next](bool succeeded) {
        if (m_isCancelled && !m_isFinishing) {
            fail(i18n("cancelled."), KilledJobError);
            return;
        }
        next(succeeded, command->printed());
    });
    command->start();
}

void Job::run(const QString &program, const QStringList &arguments,
              const std::function<void(bool succeeded, const QString &printed)> &next)
{
    run(Command::asRoot(program, arguments, this), next);
}

void Job::runSandboxed(const QString &program, const QStringList &arguments, const QStringList &environment,
                       const std::function<void(bool succeeded)> &next)
{
    const QString unit = u"%1-%2-%3"_s.arg(m_unitPrefix).arg(QCoreApplication::applicationPid()).arg(++m_unitCount);
    run(Command::sandboxed(m_paths, unit, program, arguments, environment, this), [next](bool succeeded, const QString &) {
        next(succeeded);
    });
}

void Job::findAccount(const std::function<void(std::optional<Account>)> &next)
{
    run(m_paths.getent, {u"passwd"_s, account}, [this, next](bool isFound, const QString &passwdEntry) {
        if (!isFound) {
            next(std::nullopt);
            return;
        }
        QString error;
        const std::optional<Account> linuxbrew = readAccount(passwdEntry, m_paths, error);
        if (!linuxbrew) {
            fail(error);
            return;
        }
        run(m_paths.getent, {u"group"_s, u"wheel"_s}, [this, next, linuxbrew](bool, const QString &wheelEntry) {
            const QString error = checkNotInWheel(*linuxbrew, wheelEntry);
            if (!error.isEmpty()) {
                fail(error);
                return;
            }
            next(linuxbrew);
        });
    });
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

}
