// zum install [--brew] [--flatpak] [--yes] <name>: installs a package, found
// as zum info finds it, with its source, as root: run without sudo, it runs
// itself again with sudo once the user says yes.
#pragma once

#include <QStringList>

// Runs zum install with arguments, what follows "install" (their first one
// is skipped, as a program's name), and returns its exit status.
int runInstall(const QStringList &arguments);
