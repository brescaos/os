// zum info [--brew] [--flatpak] <id>: shows what a package is, found by its
// id or its name (searching every source); several called so, lists them.
#pragma once

#include "../../lib/core/info.h"

#include <QStringList>

// Runs zum info with arguments, what follows "info" (their first one is
// skipped, as a program's name), and returns its exit status.
int runInfo(const QStringList &arguments);

// The package called term (resultsCalled()), searching every source, or only
// those asked for. Exits with an error if there's none, or if Homebrew is
// asked for and isn't installed; with several, lists them and exits with 1,
// saying to run command (zum info) with one of their ids.
SearchResult findPackageOrExit(const QString &term, const QString &command, bool isBrewAsked, bool isFlatpakAsked);

// What package's source says of it; exits with the error if it can't.
PackageInfo findInfoOrExit(const SearchResult &package);

// info as a line per field it has, "Label: value", the values aligned and
// cleaned (Terminal::cleanLine: they come from the network).
QString formatInfo(const PackageInfo &info);
