// What zum install and zum uninstall print with --format=json: JSON Lines,
// one compact object a line, flushed at once, for a program to read as they
// come (zum-desktop's progress bar). Keys and phases aren't translated.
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

// Writes {"phase":"uninstalling"} on screen at once, then
// {"phase":"uninstalling","percent":<0-100>} each time job's percent changes.
void writeUninstallProgress(KJob &job, std::FILE *screen = stdout);

// Writes the result of an uninstall that succeeded: {"uninstalled_at",
// "source", "id", "name"}. uninstalledAt: when it finished, in UTC.
void writeUninstalled(const Package &package, const QDateTime &uninstalledAt, std::FILE *screen = stdout);

// Writes the result of an uninstall that failed: {"uninstalled_at",
// "source", "id", "name", "error"}.
void writeUninstallError(const Package &package, const QDateTime &uninstalledAt, const QString &error,
                         std::FILE *screen = stdout);

// Writes {"error": error}: zum install or zum uninstall failed before its
// job, so no phase or result was written, nor will be.
void writeErrorBeforeJob(const QString &error, std::FILE *screen = stdout);
