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

// Of packages, the one called term (resultsCalled()): exits with noneError if
// there's none; with several, lists them and exits with 1, saying to run
// command with one of their ids.
SearchResult choosePackageOrExit(const QString &term, const QString &command, const QList<SearchResult> &packages,
                                 const QString &noneError);

// What package's source says of it; exits with the error if it can't.
PackageInfo findInfoOrExit(const SearchResult &package);

// info, the same fields for every source, the values aligned and cleaned
// (Terminal::cleanLine: they come from the network), one its source doesn't
// say "unknown". On a terminal, the labels in gray and the name in bold;
// elsewhere "Label: value" each.
QString formatInfo(const PackageInfo &info, bool isTerminal);
