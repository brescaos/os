#include "install.h"

#include <KLocalizedString>

#include <QFile>
#include <QFileInfo>
#include <QTimer>

#include <cerrno>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace Brew
{

namespace
{

const QString installerUrl = u"https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh"_s;
QString lastSystemError()
{
    return QString::fromLocal8Bit(std::strerror(errno));
}

}

InstallJob::InstallJob(const Paths &paths, QObject *parent)
    : Job(paths, u"zum-brew-install"_s, parent)
{
}

void InstallJob::start()
{
    QTimer::singleShot(0, this, &InstallJob::checkFolders);
}

bool InstallJob::hasInstalledHomebrew() const
{
    return m_hasInstalledHomebrew;
}

void InstallJob::checkFolders()
{
    const QString error = checkRootFolders(m_paths);
    if (!error.isEmpty()) {
        fail(error);
        return;
    }
    // Checked now, before installing what then couldn't be enabled.
    if (exists(m_paths.link()) && !isZumsLink(m_paths)) {
        fail(i18n("%1 is already there, and isn't zum's: remove it, then run this again.", m_paths.link()));
        return;
    }
    findAccount([this](const std::optional<Account> &linuxbrew) {
        prepareAccount(linuxbrew);
    });
}

void InstallJob::prepareAccount(const std::optional<Account> &linuxbrew)
{
    if (linuxbrew) {
        prepareHome(*linuxbrew);
    } else if (!m_isAccountCreated) {
        createAccount();
    } else {
        fail(i18n("the user %1 was created, but can't be found.", account));
    }
}

void InstallJob::createAccount()
{
    const QString runningText = i18n("Creating the user %1...", account);
    Q_EMIT stepStarted(runningText);
    // Its own group, not wheel's: the installer gives the prefix its primary
    // group. No password: it can't log in.
    run(m_paths.useradd,
        {u"--system"_s, u"--user-group"_s, u"--home-dir"_s, m_paths.home(), u"--no-create-home"_s, u"--shell"_s, noLoginShell,
         account},
        [this, runningText](bool succeeded, const QString &) {
            if (!succeeded) {
                Q_EMIT stepFinished(runningText, false);
                fail(i18n("the user %1 couldn't be created.", account));
                return;
            }
            Q_EMIT stepFinished(i18n("User created: %1", account), true);
            m_isAccountCreated = true;
            findAccount([this](const std::optional<Account> &linuxbrew) {
                prepareAccount(linuxbrew);
            });
        });
}

void InstallJob::prepareHome(const Account &linuxbrew)
{
    const QString home = m_paths.home();
    if (!exists(home)) {
        const QString runningText = i18n("Creating the folder %1...", home);
        Q_EMIT stepStarted(runningText);
        run(m_paths.install, {u"-d"_s, u"-m"_s, u"0755"_s, u"-o"_s, account, u"-g"_s, account, home},
            [this, runningText, home](bool succeeded, const QString &) {
                Q_EMIT stepFinished(succeeded ? i18n("Folder created: %1", home) : runningText, succeeded);
                if (succeeded) {
                    mountHome();
                } else {
                    fail(i18n("the folder %1 couldn't be created.", home));
                }
            });
        return;
    }
    const QString error = checkHome(m_paths, linuxbrew);
    if (!error.isEmpty()) {
        fail(error);
        return;
    }
    mountHome();
}

void InstallJob::mountHome()
{
    const QString home = m_paths.home();
    const QString runningText = i18n("Mounting the folder %1...", home);
    Q_EMIT stepStarted(runningText);
    // Already mounted from the second boot on: then it does nothing.
    run(m_paths.systemctl, {u"start"_s, m_paths.mountUnit}, [this, runningText, home](bool succeeded, const QString &) {
        if (!succeeded) {
            Q_EMIT stepFinished(runningText, false);
            fail(i18n("the folder %1 couldn't be mounted without setuid.", home));
            return;
        }
        // A mount on the folder itself, nosuid: not one it would only be in.
        run(m_paths.findmnt, {u"--noheadings"_s, u"--output"_s, u"OPTIONS"_s, u"--mountpoint"_s, home},
            [this, runningText, home](bool succeeded, const QString &printed) {
                if (!succeeded || !printed.trimmed().split(u',').contains(u"nosuid"_s)) {
                    Q_EMIT stepFinished(runningText, false);
                    fail(i18n("%1 isn't mounted without setuid: zum doesn't install Homebrew in it.", home));
                    return;
                }
                Q_EMIT stepFinished(i18n("Folder mounted: %1", home), true);
                installOrEnable();
            });
    });
}

void InstallJob::installOrEnable()
{
    // Root only looks at what's inside: it's linuxbrew's.
    if (QFileInfo::exists(m_paths.brew())) {
        Q_EMIT stepFinished(i18n("Homebrew is already installed"), true);
        enableBrew();
    } else if (exists(m_paths.prefix())) {
        removeUnfinishedInstallation();
    } else {
        downloadInstaller();
    }
}

void InstallJob::removeUnfinishedInstallation()
{
    const QString runningText = i18n("Removing an unfinished installation...");
    Q_EMIT stepStarted(runningText);
    runSandboxed(m_paths.rm, {u"-rf"_s, u"--one-file-system"_s, u"--"_s, m_paths.prefix(), m_paths.installer()}, {},
                 [this, runningText](bool succeeded) {
                     Q_EMIT stepFinished(succeeded ? i18n("Unfinished installation removed") : runningText, succeeded);
                     if (succeeded) {
                         downloadInstaller();
                     } else {
                         fail(i18n("the unfinished installation in %1 couldn't be removed.", m_paths.prefix()));
                     }
                 });
}

void InstallJob::downloadInstaller()
{
    m_hasStartedInstalling = true;
    const QString runningText = i18n("Downloading the installer from %1...", installerUrl);
    Q_EMIT stepStarted(runningText);
    runSandboxed(m_paths.curl, {u"--proto"_s, u"=https"_s, u"--tlsv1.2"_s, u"-fsSL"_s, u"-o"_s, m_paths.installer(), installerUrl}, {},
                 [this, runningText](bool succeeded) {
                     Q_EMIT stepFinished(succeeded ? i18n("Installer downloaded from %1", installerUrl) : runningText, succeeded);
                     if (succeeded) {
                         runInstaller();
                     } else {
                         fail(i18n("the installer couldn't be downloaded from %1.", installerUrl));
                     }
                 });
}

void InstallJob::runInstaller()
{
    const QString runningText = i18n("Installing Homebrew...");
    Q_EMIT stepStarted(runningText);
    // No terminal to ask on, never sudo, analytics off until asked.
    runSandboxed(m_paths.bash, {m_paths.installer(), u"--path="_s + m_paths.prefix()},
                 {u"NONINTERACTIVE=1"_s, u"HOMEBREW_NO_SUDO=1"_s, u"HOMEBREW_NO_ANALYTICS=1"_s}, [this, runningText](bool succeeded) {
                     Q_EMIT stepFinished(succeeded ? i18n("Homebrew installed") : runningText, succeeded);
                     if (succeeded) {
                         removeInstaller();
                     } else {
                         fail(i18n("Homebrew couldn't be installed."));
                     }
                 });
}

void InstallJob::removeInstaller()
{
    runSandboxed(m_paths.rm, {u"-f"_s, u"--"_s, m_paths.installer()}, {}, [this](bool succeeded) {
        if (!succeeded) {
            Q_EMIT warning(i18n("the installer couldn't be removed: %1", m_paths.installer()));
        }
        turnAnalyticsOff();
    });
}

void InstallJob::turnAnalyticsOff()
{
    // Before brew does anything else.
    runSandboxed(m_paths.brew(), {u"analytics"_s, u"off"_s}, {}, [this](bool succeeded) {
        if (succeeded) {
            runDoctor();
        } else {
            fail(i18n("Homebrew's analytics couldn't be turned off."));
        }
    });
}

void InstallJob::runDoctor()
{
    Q_EMIT stepStarted(i18n("Checking Homebrew (brew doctor)..."));
    // What it finds is only in its output, for the log: on BrescaOS it
    // always finds something (/home is a link, /usr/bin comes before
    // Homebrew's in PATH), so a warning would mean nothing.
    runSandboxed(m_paths.brew(), {u"doctor"_s}, {}, [this](bool) {
        Q_EMIT stepFinished(i18n("Homebrew checked"), true);
        // Installed: what fails from here on doesn't remove it.
        m_hasStartedInstalling = false;
        m_hasInstalledHomebrew = true;
        enableBrew();
    });
}

void InstallJob::enableBrew()
{
    const QString runningText = i18n("Enabling brew...");
    Q_EMIT stepStarted(runningText);
    const QByteArray binFolder = QFile::encodeName(m_paths.binFolder);
    const QByteArray link = QFile::encodeName(m_paths.link());
    const bool isEnabled = exists(m_paths.link());
    if ((!QFileInfo::exists(m_paths.binFolder) && (mkdir(binFolder.constData(), 0755) != 0 || chmod(binFolder.constData(), 0755) != 0))
        || (!isEnabled && symlink(QFile::encodeName(m_paths.shim).constData(), link.constData()) != 0)) {
        const QString error = lastSystemError();
        Q_EMIT stepFinished(runningText, false);
        fail(i18n("brew couldn't be enabled: %1", error));
        return;
    }
    Q_EMIT stepFinished(i18n("brew enabled"), true);
    succeed();
}

void InstallJob::undo(const std::function<void()> &done)
{
    if (!m_hasStartedInstalling) {
        done();
        return;
    }
    m_hasStartedInstalling = false;
    runSandboxed(m_paths.rm, {u"-rf"_s, u"--one-file-system"_s, u"--"_s, m_paths.prefix(), m_paths.installer()}, {},
                 [this, done](bool succeeded) {
                     if (!succeeded) {
                         Q_EMIT warning(i18n("what was installed couldn't be removed: remove %1 before trying again.", m_paths.prefix()));
                     }
                     done();
                 });
}

}
