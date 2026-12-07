// An error that ends zum: main() prints "zum: <message>" on stderr, unless
// it was already shown, and exits with exitStatus. Never thrown out of a
// slot or a lambda the event loop runs.
#pragma once

#include <QString>

#include <cstdlib>

struct ZumError {
    // Why, a sentence, translated; with --format=json also the JSON's
    // error (cli/output/installjson.h).
    QString message;
    int exitStatus = EXIT_FAILURE;
    // What threw it showed it already (a job's error, choosePackage()'s
    // table): main() doesn't print it again.
    bool isAlreadyShown = false;
};
