// zum info [--brew] [--flatpak] <id>: shows what a package is, found by its
// id or its name (searching every source); several called so, lists them.
#pragma once

#include "../../lib/packages/package.h"

#include <QStringList>

class Source;

// Runs zum info with arguments, what follows "info" (their first one is
// skipped, as a program's name), and returns its exit status.
int runInfo(const QStringList &arguments);

// The package called term (packagesCalled()), searching every source, or only
// those asked for (askedSources; none, every used one). Exits with an error if
// there's none, or if one asked for can't be used (usedSourcesOrExit()); with
// several, lists them and exits with 1, saying to run command (zum info) with
// one of their ids.
Package findPackageOrExit(const QString &term, const QString &command, const QList<const Source *> &askedSources);

// Of packages, the one called term (packagesCalled()): exits with noneError if
// there's none; with several, lists them and exits with 1, saying to run
// command with one of their ids.
Package choosePackageOrExit(const QString &term, const QString &command, const QList<Package> &packages,
                                 const QString &noneError);

// What package's source says of it; exits with the error if it can't.
PackageInfo findInfoOrExit(const Package &package);
