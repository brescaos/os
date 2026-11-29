// zum info [--brew] [--flatpak] <id>: shows what a package is, found by its
// id or its name (searching every source); several called so, lists them.
#pragma once

#include "../../lib/core/info.h"

#include <QStringList>

// Runs zum info with arguments, what follows "info" (their first one is
// skipped, as a program's name), and returns its exit status.
int runInfo(const QStringList &arguments);

// info as a line per field it has, "Label: value", the values aligned and
// cleaned (Terminal::cleanLine: they come from the network).
QString formatInfo(const PackageInfo &info);
