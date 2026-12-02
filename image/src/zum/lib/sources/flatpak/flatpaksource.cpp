#include "flatpaksource.h"

#include "jobs/infojob.h"
#include "jobs/installjob.h"
#include "jobs/listfeaturedjob.h"
#include "jobs/listinstalledjob.h"
#include "jobs/searchjob.h"
#include "jobs/uninstalljob.h"
#include "jobs/updatejob.h"

using namespace Qt::StringLiterals;

QString FlatpakSource::id() const
{
    return u"flatpak"_s;
}

QString FlatpakSource::name() const
{
    return u"Flatpak"_s;
}

Source::Kind FlatpakSource::kind() const
{
    return Kind::App;
}

QString FlatpakSource::themeIconName(const Package &package) const
{
    // Flatpak exports each app's icons under its id.
    return package.id;
}

bool FlatpakSource::isInstalled() const
{
    return true;
}

std::unique_ptr<SearchJob> FlatpakSource::createSearchJob(const QString &term) const
{
    return std::make_unique<Flatpak::SearchJob>(term);
}

std::unique_ptr<InfoJob> FlatpakSource::createInfoJob(const Package &package) const
{
    return std::make_unique<Flatpak::InfoJob>(package);
}

std::unique_ptr<ListInstalledJob> FlatpakSource::createListInstalledJob() const
{
    return std::make_unique<Flatpak::ListInstalledJob>();
}

std::unique_ptr<ListFeaturedJob> FlatpakSource::createListFeaturedJob(const QStringList &ids) const
{
    return std::make_unique<Flatpak::ListFeaturedJob>(ids);
}

std::unique_ptr<Job> FlatpakSource::createInstallJob(const Package &package) const
{
    return std::make_unique<Flatpak::InstallJob>(package);
}

std::unique_ptr<Job> FlatpakSource::createUninstallJob(const Package &package) const
{
    return std::make_unique<Flatpak::UninstallJob>(package);
}

std::unique_ptr<Job> FlatpakSource::createUpdateJob() const
{
    return std::make_unique<Flatpak::UpdateJob>();
}
