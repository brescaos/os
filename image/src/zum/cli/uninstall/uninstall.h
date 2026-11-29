// zum uninstall [--brew] [--flatpak] [--yes] <name>: removes an installed
// package, found by its id or its name among what each source has installed,
// with its source, then what nothing uses any more, as root: run without
// sudo, it runs itself again with sudo once the user says yes.
#pragma once

#include <QStringList>

// Runs zum uninstall with arguments, what follows "uninstall" (their first
// one is skipped, as a program's name), and returns its exit status.
int runUninstall(const QStringList &arguments);
