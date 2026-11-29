// zum update [--brew] [--flatpak]: updates the catalogs of the sources of
// software, at once.
#pragma once

#include <QStringList>

// Runs zum update with arguments, what follows "update" (their first one is
// skipped, as a program's name), and returns its exit status.
int runUpdate(const QStringList &arguments);
