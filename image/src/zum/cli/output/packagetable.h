// How zum shows a list of packages: one table, whatever their source.
#pragma once

#include "../../lib/jobs/searchjob.h"

#include <QList>
#include <QString>

// results as a table, a header and a row each, cleaned (Terminal::cleanLine:
// they come from the network). On a terminal, the header in bold and each
// row cut to columns characters, in its description.
QString formatResults(const QList<SearchResult> &results, bool isTerminal, int columns);
