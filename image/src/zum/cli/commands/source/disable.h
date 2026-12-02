// zum source disable <source>: zum no longer uses the source (search, info,
// install, update), but still removes what's installed from it.
#pragma once

#include <QStringList>

// Runs zum source disable with arguments, what follows "disable" (their
// first one is skipped, as a program's name), and returns its exit status.
int runSourceDisable(const QStringList &arguments);
