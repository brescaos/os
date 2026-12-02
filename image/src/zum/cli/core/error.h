// An error that ends zum: main() prints "zum: <message>" on stderr, if there's
// one (what was already shown has none), and exits with exitStatus. Never
// thrown out of a slot or a lambda the event loop runs.
#pragma once

#include <QString>

#include <cstdlib>

struct ZumError {
    QString message;
    int exitStatus = EXIT_FAILURE;
};
