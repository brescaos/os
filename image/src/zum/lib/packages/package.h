// A package of any source, normalized: what searching, listing what's
// installed and the featured lists find (Package), what its source says of
// it (PackageInfo) and what the Explore page shows of it (FeaturedPackage).
#pragma once

#include <QString>
#include <QStringList>

#include <optional>

struct Package {
    // The source's name in zum: "brew", "flatpak".
    QString source;
    // What installs it, unique in its source.
    QString id;
    QString name;
    QString version;
    QString description;
    // The id's last part, where the source's ids have parts (Flatpak's:
    // firefox, of org.mozilla.firefox); else empty.
    QString shortId;
};

struct PackageInfo {
    // What searching found of it.
    Package package;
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

struct FeaturedPackage {
    Package package;
    // An image of its icon, where its source has one (Flatpak's AppStream
    // catalog); else empty.
    QString iconPath;
    bool isInstalled = false;
};
