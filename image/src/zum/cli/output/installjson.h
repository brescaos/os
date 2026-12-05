// What zum install --format=json prints: JSON Lines, one compact object a
// line, flushed at once, for a program to read as they come (zum-desktop's
// progress bar). Keys and phases aren't translated.
#pragma once

#include <QDateTime>
#include <QString>

#include <cstdio>

class KJob;
struct Package;

// Writes {"phase":"installing"} on screen at once, then
// {"phase":"installing","percent":<0-100>} each time job's percent changes.
void writeInstallProgress(KJob &job, std::FILE *screen = stdout);

// Writes the result of an install that succeeded, or wasn't needed:
// {"installed_at", "source", "id", "name", "already_installed"}. installedAt:
// when it finished, in UTC.
void writeInstalled(const Package &package, const QDateTime &installedAt, bool isAlreadyInstalled,
                    std::FILE *screen = stdout);

// Writes the result of an install that failed: {"installed_at", "source",
// "id", "name", "error"}.
void writeInstallError(const Package &package, const QDateTime &installedAt, const QString &error,
                       std::FILE *screen = stdout);
