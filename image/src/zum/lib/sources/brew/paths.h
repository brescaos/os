// Where Homebrew goes, the programs that install it and what zum takes for
// root and for a system account: the system's by default; a test's only
// through the constructor of what uses them, never an environment variable or
// an option (zum runs as root).
#pragma once

#include <QFileInfo>
#include <QString>

#include <sys/types.h>

namespace Brew
{

// The system account that owns Homebrew.
inline const QString account = QStringLiteral("linuxbrew");
// Its shell: it can't log in.
inline const QString noLoginShell = QStringLiteral("/usr/sbin/nologin");

struct Paths {
    // The folder of linuxbrew's home, root's.
    QString optFolder = QStringLiteral("/var/opt");
    // Where the link to the shim goes.
    QString binFolder = QStringLiteral("/usr/local/bin");
    QString shim = QStringLiteral("/usr/libexec/zum/brew");

    // Every program by its full path, never looked up in PATH.
    QString systemdRun = QStringLiteral("/usr/bin/systemd-run");
    QString getent = QStringLiteral("/usr/bin/getent");
    QString useradd = QStringLiteral("/usr/sbin/useradd");
    QString userdel = QStringLiteral("/usr/sbin/userdel");
    QString pgrep = QStringLiteral("/usr/bin/pgrep");
    QString find = QStringLiteral("/usr/bin/find");
    QString install = QStringLiteral("/usr/bin/install");
    QString curl = QStringLiteral("/usr/bin/curl");
    QString bash = QStringLiteral("/usr/bin/bash");
    QString rm = QStringLiteral("/usr/bin/rm");
    QString systemctl = QStringLiteral("/usr/bin/systemctl");
    QString findmnt = QStringLiteral("/usr/bin/findmnt");
    // What mounts home() with nosuid (systemd/var-opt-linuxbrew.mount).
    QString mountUnit = QStringLiteral("var-opt-linuxbrew.mount");

    // The owner of the folders root writes to.
    uid_t rootUid = 0;
    // The last uid of a system account (Fedora's SYS_UID_MAX).
    uid_t lastSystemUid = 999;

    QString home() const
    {
        return optFolder + u"/linuxbrew";
    }
    // At most 26 bytes on the system (/var/opt/linuxbrew/brew is 23): the
    // installer refuses a longer one, where bottles can't move.
    QString prefix() const
    {
        return home() + u"/brew";
    }
    QString brew() const
    {
        return prefix() + u"/bin/brew";
    }
    QString installer() const
    {
        return home() + u"/install.sh";
    }
    QString link() const
    {
        return binFolder + u"/brew";
    }
};

// Whether Homebrew is installed: its brew is there.
inline bool isInstalled(const Paths &paths = {})
{
    return QFileInfo::exists(paths.brew());
}

}
