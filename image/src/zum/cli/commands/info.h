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
// those asked for (askedSources; none, every used one). Throws ZumError if
// there's none, or if one asked for can't be used (usedSources()); with
// several, as choosePackage().
Package findPackage(const QString &term, const QString &command, const QList<const Source *> &askedSources);

// Of packages, the one called term (packagesCalled()): throws ZumError with
// noneError if there's none; with several, lists them, says to run command
// with one of their ids and throws ZumError with that sentence, already shown.
Package choosePackage(const QString &term, const QString &command, const QList<Package> &packages, const QString &noneError);

// What package's source says of it; throws ZumError, after the job's error,
// if it can't.
PackageInfo findInfo(const Package &package);
