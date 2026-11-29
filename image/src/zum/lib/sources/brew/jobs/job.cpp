#include "job.h"

#include "../../../core/command.h"
#include "../sandbox.h"

#include <KLocalizedString>

#include <QCoreApplication>
#include <QFileInfo>

using namespace Qt::StringLiterals;

namespace Brew
{

namespace
{

QString notInstalledError()
{
    return i18n("Homebrew isn't installed. An administrator can install it with: sudo zum source install brew");
}

}

Job::Job(const Paths &paths, const QString &unitPrefix, QObject *parent)
    : ::Job(parent)
    , m_paths(paths)
    , m_unitPrefix(unitPrefix)
{
}

void Job::runSandboxed(const QString &program, const QStringList &arguments, const QStringList &environment,
                       const std::function<void(bool succeeded)> &next)
{
    const QString unit = u"%1-%2-%3"_s.arg(m_unitPrefix).arg(QCoreApplication::applicationPid()).arg(++m_unitCount);
    const QStringList systemdRunArguments = sandboxArguments(m_paths, unit, program, arguments, environment);
    run(Command::inUnit(m_paths.systemdRun, systemdRunArguments, m_paths.systemctl, unit, this), [next](bool succeeded, const QString &) {
        next(succeeded);
    });
}

void Job::findAccount(const std::function<void(std::optional<Account>)> &next)
{
    query(m_paths.getent, {u"passwd"_s, account}, [this, next](bool isFound, const QString &passwdEntry) {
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
        query(m_paths.getent, {u"group"_s, u"wheel"_s}, [this, next, linuxbrew](bool, const QString &wheelEntry) {
            const QString error = checkNotInWheel(*linuxbrew, wheelEntry);
            if (!error.isEmpty()) {
                fail(error);
                return;
            }
            next(linuxbrew);
        });
    });
}

void Job::mountHome(const std::function<void()> &next)
{
    const QString home = m_paths.home();
    const QString runningText = i18n("Mounting the folder %1...", home);
    Q_EMIT stepStarted(runningText);
    // Already mounted from the second boot on: then it does nothing.
    run(m_paths.systemctl, {u"start"_s, m_paths.mountUnit}, [this, runningText, home, next](bool succeeded, const QString &) {
        if (!succeeded) {
            Q_EMIT stepFinished(runningText, false);
            fail(i18n("the folder %1 couldn't be mounted without setuid.", home));
            return;
        }
        // A mount on the folder itself, nosuid: not one it would only be in.
        query(m_paths.findmnt, {u"--noheadings"_s, u"--output"_s, u"OPTIONS"_s, u"--mountpoint"_s, home},
            [this, runningText, home, next](bool succeeded, const QString &printed) {
                if (!succeeded || !printed.trimmed().split(u',').contains(u"nosuid"_s)) {
                    Q_EMIT stepFinished(runningText, false);
                    fail(i18n("%1 isn't mounted without setuid: zum doesn't run Homebrew in it.", home));
                    return;
                }
                Q_EMIT stepFinished(i18n("Folder mounted: %1", home), true);
                next();
            });
    });
}

void Job::prepareHomebrew(const std::function<void()> &next)
{
    findAccount([this, next](const std::optional<Account> &linuxbrew) {
        if (!linuxbrew) {
            fail(notInstalledError());
            return;
        }
        const QString error = checkHome(m_paths, *linuxbrew);
        if (!error.isEmpty()) {
            fail(error);
            return;
        }
        mountHome([this, next] {
            // Root only looks at what's inside: it's linuxbrew's.
            if (!QFileInfo::exists(m_paths.brew())) {
                fail(notInstalledError());
                return;
            }
            next();
        });
    });
}

}
