// How zum runs flatpak as root: in a unit of its own, so that stopping the
// unit stops it and everything it started (it downloads, and can take a
// while), with nothing of zum's environment.
#pragma once

#include "paths.h"

#include <QStringList>

namespace Flatpak
{

// systemd-run's arguments (paths.systemdRun) that run paths.flatpak with
// arguments in the unit unit (systemctl stop ends it).
QStringList unitArguments(const Paths &paths, const QString &unit, const QStringList &arguments);

}
