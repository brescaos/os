// How every command of Homebrew runs: as linuxbrew, in a sandbox systemd
// starts for it (README.md), never as root.
#pragma once

#include "paths.h"

#include <QStringList>

namespace Brew
{

// systemd-run's arguments (paths.systemdRun) that run program with arguments
// as linuxbrew in its sandbox, with environment's KEY=VALUE besides its own:
// nothing else of zum's environment but a valid LANG.
QStringList sandboxArguments(const Paths &paths, const QString &program, const QStringList &arguments,
                             const QStringList &environment = {});

}
