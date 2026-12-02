// Which sources a command uses, and their names.
#pragma once

#include <QString>

struct UsedSources {
    bool isBrewUsed = false;
    bool isFlatpakUsed = false;
};

// The sources a command that reads their catalogs uses: those asked for
// (--brew, --flatpak), or, if none is, every enabled one (Homebrew only if
// it's installed). Exits with an error if one asked for is disabled, or if
// Homebrew is and isn't installed.
UsedSources usedSourcesOrExit(bool isBrewAsked, bool isFlatpakAsked);

// Whether Homebrew is installed. Root only looks at what's inside: it's
// linuxbrew's.
bool isBrewInstalled();

// source's (brew, flatpak) name for people: Homebrew, Flatpak.
QString sourceName(const QString &source);

// The error for source not being enabled, saying how to enable it.
QString disabledError(const QString &source);

// The error for no source being enabled, for what reads their catalogs.
QString noSourceEnabledError();
