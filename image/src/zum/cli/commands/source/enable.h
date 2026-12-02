// zum source enable <source>: zum uses the source again (search, info,
// install, update).
#pragma once

#include <QStringList>

// Runs zum source enable with arguments, what follows "enable" (their first
// one is skipped, as a program's name), and returns its exit status.
int runSourceEnable(const QStringList &arguments);
