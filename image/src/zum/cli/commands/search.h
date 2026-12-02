// zum search <name>: searches every source's catalog, as the user, and
// shows what it finds in one table, the best first.
#pragma once

#include "../../lib/jobs/searchjob.h"

#include <QStringList>

// Runs zum search with arguments, what follows "search" (their first one is
// skipped, as a program's name), and returns its exit status.
int runSearch(const QStringList &arguments);
