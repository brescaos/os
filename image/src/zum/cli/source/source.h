// zum source: the sources of software (Homebrew, brew, and Flatpak,
// flatpak), and what its commands share.
#pragma once

#include <QStringList>

// Runs zum source with arguments, what follows "source" (their first one is
// skipped, as a program's name), and returns its exit status.
int runSource(const QStringList &arguments);

// Exits with an error unless a command's positional arguments are one of
// sources; returns it.
QString checkSource(const QStringList &positionalArguments, const QStringList &sources = {QStringLiteral("brew")});

// Runs zum source enable (isEnabled) or disable with arguments, which
// description and usage are the help of: writes it in the settings
// (lib/core/settings.h), as root; Homebrew only once it's installed.
int switchSource(const QStringList &arguments, bool isEnabled, const QString &description, const QString &usage);
