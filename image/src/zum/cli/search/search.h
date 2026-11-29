// zum search <name>: searches every source's catalog, as the user, and
// shows what it finds in one table, the best first.
#pragma once

#include "../../lib/core/search.h"

#include <QStringList>

// Runs zum search with arguments, what follows "search" (their first one is
// skipped, as a program's name), and returns its exit status.
int runSearch(const QStringList &arguments);

// results as a table, a header and a row each, cleaned (Terminal::cleanLine:
// they come from the network). On a terminal, the header in bold and each
// row cut to columns characters, in its description.
QString formatResults(const QList<SearchResult> &results, bool isTerminal, int columns);
