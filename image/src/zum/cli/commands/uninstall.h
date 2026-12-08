// zum uninstall [--brew] [--flatpak] [--yes] [--format=json|text] <name>:
// removes an installed package, found by its id or its name among what each
// source has installed, with its source, then what nothing uses any more, as
// root: run without sudo, it runs itself again with sudo once the user says
// yes. With --format=json (and --yes), its progress and result as JSON Lines
// (../output/installjson.h).
#pragma once

#include <QStringList>

// Runs zum uninstall with arguments, what follows "uninstall" (their first
// one is skipped, as a program's name), and returns its exit status.
int runUninstall(const QStringList &arguments);
