// zum source uninstall <source>: removes a source and everything installed
// from it, for every user.
#pragma once

#include <QStringList>

// Runs zum source uninstall with arguments, what follows "uninstall" (their
// first one is skipped, as a program's name), and returns its exit status.
int runSourceUninstall(const QStringList &arguments);
