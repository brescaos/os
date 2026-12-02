// One zum at a time changes or updates the sources.
#pragma once

#include <QString>

// Takes lockPath, held until zum exits: throws ZumError if another zum
// holds it, or if it can't be opened. Run as root.
void acquireLock(const QString &lockPath = QStringLiteral("/run/zum.lock"));
