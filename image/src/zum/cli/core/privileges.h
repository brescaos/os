// Who zum runs as: what each command takes, and running it again as root.
#pragma once

#include <QString>
#include <QStringList>

// Throws ZumError with error if zum runs as root: what searches and shows
// runs as the user.
void requireUser(const QString &error);

// Throws ZumError with error unless zum runs as root.
void requireRoot(const QString &error);

// Throws ZumError if zum runs as root without sudo or pkexec: what installs
// and removes looks as the user who ran them, and root alone has none.
void requireUserOrSudo();

// Runs zum again as root, with arguments (install --yes …), through sudo,
// which asks for the user's password; throws ZumError if sudo can't run.
[[noreturn]] void runWithSudo(const QStringList &arguments);
