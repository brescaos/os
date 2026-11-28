// zum source: the sources of software (today only Homebrew, brew).
#pragma once

#include <QStringList>

// Runs zum source with arguments, what follows "source" (their first one is
// skipped, as a program's name), and returns its exit status.
int runSource(const QStringList &arguments);
