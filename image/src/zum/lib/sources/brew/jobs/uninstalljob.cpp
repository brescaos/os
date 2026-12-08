#include "uninstalljob.h"

#include <KLocalizedString>

#include <QFile>
#include <QTimer>

#include <cerrno>
#include <cstring>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace Brew
{

UninstallJob::UninstallJob(const Paths &paths, QObject *parent)
    : Job(paths, u"zum-brew-uninstall"_s, parent)
{
}

void UninstallJob::start()
{
    QTimer::singleShot(0, this, &UninstallJob::checkFolders);
}

void UninstallJob::checkFolders()
{
    const QString error = checkRootFolders(m_paths);
    if (!error.isEmpty()) {
        fail(error);
        return;
    }
    findAccount([this](const std::optional<Account> &linuxbrew) {
        checkHome(linuxbrew);
    });
}

void UninstallJob::checkHome(const std::optional<Account> &linuxbrew)
{
    m_hasAccount = linuxbrew.has_value();
    m_hasHome = exists(m_paths.home());
    if (!m_hasHome) {
        checkProcesses();
        return;
    }
    // Without linuxbrew, whose it is can't be told: it may be someone else's.
    if (!linuxbrew) {
        fail(i18n("%1 is there, but the user %2 isn't: zum doesn't remove it.", m_paths.home(), account));
        return;
    }
    const QString error = Brew::checkHome(m_paths, *linuxbrew);
    if (!error.isEmpty()) {
        fail(error);
        return;
    }
    checkProcesses();
}

void UninstallJob::checkProcesses()
{
    if (!m_hasAccount) {
        disableBrew();
        return;
    }
    // userdel would refuse, and what's running would go on with its
    // files gone.
    query(m_paths.pgrep, {u"-u"_s, account}, [this](bool isRunning, const QString &) {
        if (isRunning) {
            fail(i18n("the user %1 is running something, maybe brew: try again when it finishes.", account));
            return;
        }
        disableBrew();
    });
}

void UninstallJob::disableBrew()
{
    if (isZumsLink(m_paths)) {
        const QString runningText = i18n("Disabling brew...");
        Q_EMIT stepStarted(runningText);
        if (unlink(QFile::encodeName(m_paths.link()).constData()) != 0) {
            const QString error = QString::fromLocal8Bit(std::strerror(errno));
            Q_EMIT stepFinished(runningText, false);
            fail(i18n("brew couldn't be disabled: %1", error));
            return;
        }
        Q_EMIT stepFinished(i18n("brew disabled"), true);
        m_hasRemovedSomething = true;
    } else if (exists(m_paths.link())) {
        Q_EMIT warning(i18n("%1 isn't zum's: it stays.", m_paths.link()));
    }
    removeHomebrew();
}

void UninstallJob::removeHomebrew()
{
    if (!m_hasHome) {
        removeAccount();
        return;
    }
    const QString runningText = i18n("Removing Homebrew...");
    Q_EMIT stepStarted(runningText);
    // Everything in linuxbrew's home, as linuxbrew: root never removes
    // anything in it. -xdev: never in a file system mounted in it.
    runSandboxed(m_paths.find, {m_paths.home(), u"-mindepth"_s, u"1"_s, u"-xdev"_s, u"-delete"_s}, {},
                 [this, runningText](bool succeeded) {
                     Q_EMIT stepFinished(succeeded ? i18n("Homebrew removed") : runningText, succeeded);
                     if (!succeeded) {
                         fail(i18n("Homebrew couldn't be removed from %1.", m_paths.home()));
                         return;
                     }
                     m_hasRemovedSomething = true;
                     unmountHome();
                 });
}

void UninstallJob::unmountHome()
{
    const QString home = m_paths.home();
    const QString runningText = i18n("Unmounting the folder %1...", home);
    Q_EMIT stepStarted(runningText);
    run(m_paths.systemctl, {u"stop"_s, m_paths.mountUnit}, [this, runningText, home](bool succeeded, const QString &) {
        Q_EMIT stepFinished(succeeded ? i18n("Folder unmounted: %1", home) : runningText, succeeded);
        if (succeeded) {
            removeHome();
        } else {
            fail(i18n("the folder %1 couldn't be unmounted.", home));
        }
    });
}

void UninstallJob::removeHome()
{
    const QString home = m_paths.home();
    const QString runningText = i18n("Removing the folder %1...", home);
    Q_EMIT stepStarted(runningText);
    // Only an empty folder: if anything came in since, it stays.
    if (rmdir(QFile::encodeName(home).constData()) != 0) {
        const QString error = QString::fromLocal8Bit(std::strerror(errno));
        Q_EMIT stepFinished(runningText, false);
        fail(i18n("the folder %1 couldn't be removed: %2", home, error));
        return;
    }
    Q_EMIT stepFinished(i18n("Folder removed: %1", home), true);
    removeAccount();
}

void UninstallJob::removeAccount()
{
    if (!m_hasAccount) {
        finishUninstalling();
        return;
    }
    const QString runningText = i18n("Removing the user %1...", account);
    Q_EMIT stepStarted(runningText);
    // Its group with it; its home is gone already.
    run(m_paths.userdel, {account}, [this, runningText](bool succeeded, const QString &) {
        Q_EMIT stepFinished(succeeded ? i18n("User removed: %1", account) : runningText, succeeded);
        if (!succeeded) {
            fail(i18n("the user %1 couldn't be removed.", account));
            return;
        }
        m_hasRemovedSomething = true;
        finishUninstalling();
    });
}

void UninstallJob::finishUninstalling()
{
    if (!m_hasRemovedSomething) {
        Q_EMIT stepFinished(i18n("Homebrew isn't installed"), true);
    }
    succeed();
}

}
