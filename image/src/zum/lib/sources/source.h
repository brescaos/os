// A source of software (Homebrew, Flatpak): what zum knows of it and the
// jobs that search, show, list, install, remove and update its packages,
// whatever the source. Every source is one of Sources::all() (sources.h).
#pragma once

#include "../core/job.h"
#include "../jobs/infojob.h"
#include "../jobs/listfeaturedjob.h"
#include "../jobs/listinstalledjob.h"
#include "../jobs/searchjob.h"

#include <QString>
#include <QStringList>

#include <memory>

class Source
{
public:
    // What it installs: apps, with a window, or tools for the terminal.
    enum class Kind { App, TerminalTool };

    virtual ~Source() = default;

    // Its name in zum, its packages' source and its option: brew, flatpak.
    virtual QString id() const = 0;
    // Its name for people: Homebrew, Flatpak.
    virtual QString name() const = 0;
    virtual Kind kind() const = 0;
    // The name of package's icon in the icon theme, where the source exports
    // its packages' icons there; else empty.
    virtual QString themeIconName(const Package &package) const = 0;
    // Whether it's there to run: Homebrew once zum installs it.
    virtual bool isInstalled() const = 0;
    // Whether the settings enable it (zum source enable).
    bool isEnabled() const;
    // Installed and enabled: what reads catalogs searches it.
    bool isUsed() const;

    virtual std::unique_ptr<SearchJob> createSearchJob(const QString &term) const = 0;
    virtual std::unique_ptr<InfoJob> createInfoJob(const Package &package) const = 0;
    virtual std::unique_ptr<ListInstalledJob> createListInstalledJob() const = 0;
    virtual std::unique_ptr<ListFeaturedJob> createListFeaturedJob(const QStringList &ids) const = 0;
    // Run as root.
    virtual std::unique_ptr<Job> createInstallJob(const Package &package) const = 0;
    virtual std::unique_ptr<Job> createUninstallJob(const Package &package) const = 0;
    virtual std::unique_ptr<Job> createUpdateJob() const = 0;
};
