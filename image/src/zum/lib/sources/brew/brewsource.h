// Homebrew's formulae (paths.h), once zum source install brew installs it.
#pragma once

#include "../source.h"

class BrewSource : public Source
{
public:
    QString id() const override;
    QString name() const override;
    Kind kind() const override;
    QString themeIconName(const Package &package) const override;
    bool isInstalled() const override;

    std::unique_ptr<SearchJob> createSearchJob(const QString &term) const override;
    std::unique_ptr<InfoJob> createInfoJob(const Package &package) const override;
    std::unique_ptr<ListInstalledJob> createListInstalledJob() const override;
    std::unique_ptr<ListFeaturedJob> createListFeaturedJob(const QStringList &ids) const override;
    std::unique_ptr<Job> createInstallJob(const Package &package) const override;
    std::unique_ptr<Job> createUninstallJob(const Package &package) const override;
    std::unique_ptr<Job> createUpdateJob() const override;
};
