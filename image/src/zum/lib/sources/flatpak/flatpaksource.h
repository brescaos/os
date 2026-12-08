// Flatpak's apps, of the system's remote (paths.h): always installed.
#pragma once

#include "paths.h"
#include "../source.h"

class FlatpakSource : public Source
{
public:
    // The system's folders and programs; a test's through paths.
    explicit FlatpakSource(const Flatpak::Paths &paths = {});

    QString id() const override;
    QString name() const override;
    Kind kind() const override;
    // The remote's catalog's image of it, as Explore shows it; else, once
    // it's installed, the name its menu entry gives it in the icon theme;
    // else its id there.
    QString iconSource(const Package &package) const override;
    bool isInstalled() const override;

    std::unique_ptr<SearchJob> createSearchJob(const QString &term) const override;
    std::unique_ptr<InfoJob> createInfoJob(const Package &package) const override;
    std::unique_ptr<ListInstalledJob> createListInstalledJob() const override;
    std::unique_ptr<ListFeaturedJob> createListFeaturedJob(const QStringList &ids) const override;
    std::unique_ptr<Job> createInstallJob(const Package &package) const override;
    std::unique_ptr<Job> createUninstallJob(const Package &package) const override;
    std::unique_ptr<Job> createUpdateJob() const override;

private:
    const Flatpak::Paths m_paths;
};
