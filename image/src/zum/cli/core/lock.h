// One zum at a time changes or updates the sources.
#pragma once

#include <QString>

// Takes lockPath, held until zum exits; if another zum holds it, says so on
// stderr and waits for it. Throws ZumError if it can't be opened or
// locked. Run as root.
void acquireLock(const QString &lockPath = QStringLiteral("/run/zum.lock"));
