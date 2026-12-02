// How zum shows a list of packages: one table, whatever their source.
#pragma once

#include "../../lib/packages/package.h"

#include <QList>
#include <QString>

// packages as a table, a header and a row each, cleaned (Terminal::cleanLine:
// they come from the network). On a terminal, the header in bold and each
// row cut to columns characters, in its description.
QString formatPackageTable(const QList<Package> &packages, bool isTerminal, int columns);
