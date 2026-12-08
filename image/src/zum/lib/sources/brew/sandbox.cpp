#include "sandbox.h"

#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace Brew
{

namespace
{

// The locale of whoever runs zum, for what Homebrew prints. It comes from the
// environment: anything but a locale's name is C.UTF-8.
QString locale()
{
    static const QRegularExpression localeName(u"^[A-Za-z0-9_.@-]+$"_s);
    const QString lang = qEnvironmentVariable("LANG");
    return localeName.match(lang).hasMatch() ? lang : u"C.UTF-8"_s;
}

}

QStringList sandboxArguments(const Paths &paths, const QString &unit, const QString &program, const QStringList &arguments,
                             const QStringList &environment)
{
    const QString home = paths.home();
    QStringList sandbox{
        u"--unit="_s + unit,
        u"--uid="_s + account,
        u"--gid="_s + account,
        // Its output through systemd-run's (zum's pipes, never a terminal),
        // until it ends; then the unit is gone, every process it left too.
        u"--pipe"_s,
        u"--wait"_s,
        u"--collect"_s,
        u"--quiet"_s,
        u"--property=WorkingDirectory="_s + home,
        // It writes only to linuxbrew's home; the users' homes and the
        // system's /tmp don't exist for it.
        u"--property=ProtectSystem=strict"_s,
        u"--property=ReadWritePaths="_s + home,
        u"--property=ProtectHome=yes"_s,
        u"--property=PrivateTmp=yes"_s,
        u"--property=PrivateDevices=yes"_s,
        // It never gains a privilege. Not RestrictSUIDSGID: its filter makes
        // openat2() fail (ENOSYS), and tar, then, Homebrew's installer.
        u"--property=NoNewPrivileges=yes"_s,
        u"--property=CapabilityBoundingSet="_s,
        // Nothing of the kernel's.
        u"--property=ProtectKernelTunables=yes"_s,
        u"--property=ProtectKernelModules=yes"_s,
        u"--property=ProtectKernelLogs=yes"_s,
        u"--property=ProtectControlGroups=yes"_s,
        u"--property=LockPersonality=yes"_s,
        u"--property=RestrictRealtime=yes"_s,
        // Its whole environment: a unit inherits nothing of zum's.
        u"--setenv=HOME="_s + home,
        u"--setenv=USER="_s + account,
        u"--setenv=LOGNAME="_s + account,
        u"--setenv=PATH=/usr/bin:/usr/sbin:"_s + paths.prefix() + u"/bin"_s,
        u"--setenv=LANG="_s + locale(),
    };
    for (const QString &variable : environment) {
        sandbox << u"--setenv="_s + variable;
    }
    return sandbox << u"--"_s << program << arguments;
}

}
