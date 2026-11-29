// What every source's information about a package shares: its job and what
// it finds, normalized.
#pragma once

#include "search.h"

#include <QStringList>

struct PackageInfo {
    // What searching found of it.
    SearchResult package;
    bool isInstalled = false;
    // If the source says it.
    QString installedVersion;
    QString license;
    // What each source knows, else empty: how much installing downloads
    // (Flatpak), its website and what it needs (Homebrew).
    QString downloadSize;
    QString homepage;
    QStringList dependencies;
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
