#include "install.h"

#include "../command.h"

#include <KLocalizedString>

#include <QCoreApplication>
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
const QString noLoginShell = u"/usr/sbin/nologin"_s;

// lstat(2): never follows a link.
bool readStatus(const QString &path, struct stat &status)
{
    return lstat(QFile::encodeName(path).constData(), &status) == 0;
}

QString lastSystemError()
{
    return QString::fromLocal8Bit(std::strerror(errno));
}

// Why root shouldn't write to folder (empty if it can): someone else could
// put something there, or replace it, before root does.
QString checkRootFolder(const QString &folder, uid_t rootUid)
{
    struct stat status;
    if (!readStatus(folder, status)) {
        return i18n("%1 can't be read: %2", folder, lastSystemError());
    }
    if (!S_ISDIR(status.st_mode) || status.st_uid != rootUid || (status.st_mode & (S_IWGRP | S_IWOTH)) != 0) {
        return i18n("%1 must be a folder of root's that only root can write to.", folder);
    }
    return {};
}

}

InstallJob::InstallJob(const Paths &paths, QObject *parent)
    : KJob(parent)
    , m_paths(paths)
{
}

void InstallJob::start()
{
    QTimer::singleShot(0, this, &InstallJob::checkFolders);
}

void InstallJob::cancel()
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

void InstallJob::checkFolders()
{
    QString error = checkRootFolder(m_paths.optFolder, m_paths.rootUid);
    if (error.isEmpty()) {
        // Created when brew is enabled, in a folder that must be root's too.
        // /usr/local is a link on Fedora bootc, in the read-only /usr.
        const bool hasBinFolder = QFileInfo::exists(m_paths.binFolder);
        error = hasBinFolder ? checkRootFolder(m_paths.binFolder, m_paths.rootUid)
                             : checkRootFolder(QFileInfo(m_paths.binFolder).canonicalPath(), m_paths.rootUid);
    }
    if (!error.isEmpty()) {
        fail(error);
        return;
    }
    // Checked now, before installing what then couldn't be enabled.
    struct stat status;
    if (readStatus(m_paths.link(), status)
        && (!S_ISLNK(status.st_mode) || QFile::symLinkTarget(m_paths.link()) != QFileInfo(m_paths.shim).absoluteFilePath())) {
        fail(i18n("%1 is already there, and isn't zum's: remove it, then run this again.", m_paths.link()));
        return;
    }
    lookUpAccount();
}

void InstallJob::lookUpAccount()
{
    run(m_paths.getent, {u"passwd"_s, account}, [this](bool succeeded, const QString &printed) {
        if (succeeded) {
            checkAccount(printed.trimmed());
        } else if (!m_isAccountCreated) {
            createAccount();
        } else {
            fail(i18n("the user %1 was created, but can't be found.", account));
        }
    });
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
            lookUpAccount();
        });
}

void InstallJob::checkAccount(const QString &passwdEntry)
{
    // name:password:uid:gid:gecos:home:shell
    const QStringList fields = passwdEntry.split(u':');
    bool isUidValid = false;
    bool isGidValid = false;
    const uint uid = fields.value(2).toUInt(&isUidValid);
    const uint gid = fields.value(3).toUInt(&isGidValid);
    if (fields.size() != 7 || !isUidValid || !isGidValid) {
        fail(i18n("the user %1 can't be read.", account));
    } else if (uid < 1 || uid > m_paths.lastSystemUid) {
        fail(i18n("the user %1 already exists, and isn't a system account: zum doesn't take it over.", account));
    } else if (fields.at(6) != noLoginShell) {
        fail(i18n("the user %1 already exists, and can log in: zum doesn't take it over.", account));
    } else if (fields.at(5) != m_paths.home()) {
        fail(i18n("the user %1 already exists, and its home isn't %2: zum doesn't take it over.", account, m_paths.home()));
    } else {
        checkWheel(uid, gid);
    }
}

void InstallJob::checkWheel(uid_t uid, gid_t gid)
{
    run(m_paths.getent, {u"group"_s, u"wheel"_s}, [this, uid, gid](bool succeeded, const QString &printed) {
        // name:password:gid:members
        const QStringList fields = printed.trimmed().split(u':');
        if (succeeded && (fields.value(2).toUInt() == gid || fields.value(3).split(u',').contains(account))) {
            fail(i18n("the user %1 already exists, and is an administrator (group wheel): zum doesn't take it over.", account));
            return;
        }
        m_accountUid = uid;
        prepareHome();
    });
}

void InstallJob::prepareHome()
{
    const QString home = m_paths.home();
    struct stat status;
    if (!readStatus(home, status)) {
        const QString runningText = i18n("Creating the folder %1...", home);
        Q_EMIT stepStarted(runningText);
        run(m_paths.install, {u"-d"_s, u"-m"_s, u"0755"_s, u"-o"_s, account, u"-g"_s, account, home},
            [this, runningText, home](bool succeeded, const QString &) {
                Q_EMIT stepFinished(succeeded ? i18n("Folder created: %1", home) : runningText, succeeded);
                if (succeeded) {
                    protectHome();
                } else {
                    fail(i18n("the folder %1 couldn't be created.", home));
                }
            });
        return;
    }
    if (!S_ISDIR(status.st_mode) || status.st_uid != m_accountUid || (status.st_mode & S_IWOTH) != 0) {
        fail(i18n("%1 is already there, and isn't the folder of the user %2: zum doesn't take it over.", home, account));
        return;
    }
    protectHome();
}

void InstallJob::protectHome()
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
    struct stat status;
    // Root only looks at what's inside: it's linuxbrew's.
    if (QFileInfo::exists(m_paths.brew())) {
        Q_EMIT stepFinished(i18n("Homebrew is already installed"), true);
        enableBrew();
    } else if (readStatus(m_paths.prefix(), status)) {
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
        enableBrew();
    });
}

void InstallJob::enableBrew()
{
    const QString runningText = i18n("Enabling brew...");
    Q_EMIT stepStarted(runningText);
    const QByteArray binFolder = QFile::encodeName(m_paths.binFolder);
    const QByteArray link = QFile::encodeName(m_paths.link());
    struct stat status;
    const bool isEnabled = readStatus(m_paths.link(), status);
    if ((!QFileInfo::exists(m_paths.binFolder) && (mkdir(binFolder.constData(), 0755) != 0 || chmod(binFolder.constData(), 0755) != 0))
        || (!isEnabled && symlink(QFile::encodeName(m_paths.shim).constData(), link.constData()) != 0)) {
        const QString error = lastSystemError();
        Q_EMIT stepFinished(runningText, false);
        fail(i18n("brew couldn't be enabled: %1", error));
        return;
    }
    Q_EMIT stepFinished(i18n("brew enabled"), true);
    m_isFinishing = true;
    emitResult();
}

void InstallJob::run(Command *command, const std::function<void(bool succeeded, const QString &printed)> &next)
{
    m_runningCommand = command;
    connect(command, &Command::output, this, &InstallJob::output);
    connect(command, &Command::finished, this, [this, command, next](bool succeeded) {
        if (m_isCancelled && !m_isFinishing) {
            fail(i18n("cancelled."), KilledJobError);
            return;
        }
        next(succeeded, command->printed());
    });
    command->start();
}

void InstallJob::run(const QString &program, const QStringList &arguments,
                     const std::function<void(bool succeeded, const QString &printed)> &next)
{
    run(Command::asRoot(program, arguments, this), next);
}

void InstallJob::runSandboxed(const QString &program, const QStringList &arguments, const QStringList &environment,
                              const std::function<void(bool succeeded)> &next)
{
    const QString unit = u"zum-brew-install-%1-%2"_s.arg(QCoreApplication::applicationPid()).arg(++m_unitCount);
    run(Command::sandboxed(m_paths, unit, program, arguments, environment, this), [next](bool succeeded, const QString &) {
        next(succeeded);
    });
}

void InstallJob::fail(const QString &errorText, int error)
{
    m_isFinishing = true;
    const auto finish = [this, errorText, error] {
        setError(error);
        setErrorText(errorText);
        emitResult();
    };
    if (!m_hasStartedInstalling) {
        finish();
        return;
    }
    // What was installed, so that trying again starts afresh; linuxbrew's
    // account and home stay, for next time.
    m_hasStartedInstalling = false;
    runSandboxed(m_paths.rm, {u"-rf"_s, u"--one-file-system"_s, u"--"_s, m_paths.prefix(), m_paths.installer()}, {},
                 [this, finish](bool succeeded) {
                     if (!succeeded) {
                         Q_EMIT warning(i18n("what was installed couldn't be removed: remove %1 before trying again.", m_paths.prefix()));
                     }
                     finish();
                 });
}

}
