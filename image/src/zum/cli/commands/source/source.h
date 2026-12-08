// zum source: the sources of software (Homebrew, brew, and Flatpak,
// flatpak), and what its commands share.
#pragma once

#include <QStringList>

// Runs zum source with arguments, what follows "source" (their first one is
// skipped, as a program's name), and returns its exit status.
int runSource(const QStringList &arguments);

// The one of sources a command's positional arguments are: throws ZumError
// unless they're one of them.
QString checkSource(const QStringList &positionalArguments, const QStringList &sources = {QStringLiteral("brew")});

enum class SourceSwitch { Enable, Disable };

// Runs zum source enable or disable (sourceSwitch) with arguments, which
// description and usage are the help of: writes it in the settings
// (lib/core/settings.h), as root; Homebrew only once it's installed.
int switchSource(const QStringList &arguments, SourceSwitch sourceSwitch, const QString &description, const QString &usage);
