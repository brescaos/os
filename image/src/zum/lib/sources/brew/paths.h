// Where Homebrew goes and the programs that install it: the system's by
// default; a test's only through the constructor of what uses them, never an
// environment variable or an option (zum runs as root).
#pragma once

#include <QString>

namespace Brew
{

// The system account that owns Homebrew.
inline const QString account = QStringLiteral("linuxbrew");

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
    QString install = QStringLiteral("/usr/bin/install");
    QString curl = QStringLiteral("/usr/bin/curl");
    QString bash = QStringLiteral("/usr/bin/bash");
    QString rm = QStringLiteral("/usr/bin/rm");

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

}
