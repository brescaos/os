// zum source install <source>: installs a source of software and enables it.
#pragma once

#include <QStringList>

// Runs zum source install with arguments, what follows "install" (their
// first one is skipped, as a program's name), and returns its exit status.
int runSourceInstall(const QStringList &arguments);
