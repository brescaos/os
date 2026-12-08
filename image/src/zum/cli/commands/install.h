// zum install [--brew] [--flatpak] [--yes] [--format=json|text] <name>:
// installs a package, found as zum info finds it, with its source, as root:
// run without sudo, it runs itself again with sudo once the user says yes;
// zum-desktop runs it as root with pkexec (--yes --format=json).
// With --format=json (and --yes), its progress and result as JSON Lines
// (../output/installjson.h).
#pragma once

#include <QStringList>

// Runs zum install with arguments, what follows "install" (their first one
// is skipped, as a program's name), and returns its exit status.
int runInstall(const QStringList &arguments);
