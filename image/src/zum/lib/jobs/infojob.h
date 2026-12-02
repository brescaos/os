// What every source's information about a package shares: its job and what
// it finds, normalized.
#pragma once

#include "searchjob.h"

#include <QStringList>

#include <optional>

struct PackageInfo {
    // What searching found of it.
    SearchResult package;
    bool isInstalled = false;
    // If the source says them: the installed one's version, and whether a
    // newer one is there to update to.
    QString installedVersion;
    std::optional<bool> isUpdateAvailable;
    QString license;
    // What its source knows, else empty: how much installing downloads (not
    // Homebrew), its website, and what installs with it for it to run
    // (Homebrew: its formulae; Flatpak: its runtime and version).
    QString downloadSize;
    QString homepage;
    // What it is, longer than its description, as plain text: paragraphs
    // separated by an empty line, a list's items each "• item" on its line
    // (Flatpak's AppStream catalog, its untranslated text); else empty.
    QString fullDescription;
    QStringList dependencies;
    // Its screenshots' images, where its source has them (Flatpak's
    // AppStream catalog: each one's smallest thumbnail at least 624 pixels
    // wide, else its original), in the catalog's order.
    QStringList screenshots;
};

// Finds out about package, which searching its source found, as the user:
// never as root.
class InfoJob : public Job
{
    Q_OBJECT

public:
    // What it found, once it has finished without an error.
    virtual PackageInfo info() const = 0;

protected:
    InfoJob(const SearchResult &package, QObject *parent);

    const SearchResult m_package;
};
