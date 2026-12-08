#include "flatpaksource.h"

#include "jobs/infojob.h"
#include "jobs/installjob.h"
#include "jobs/listfeaturedjob.h"
#include "jobs/listinstalledjob.h"
#include "jobs/searchjob.h"
#include "jobs/uninstalljob.h"
#include "jobs/updatejob.h"

#include <QFileInfo>
#include <QSettings>
#include <QUrl>

using namespace Qt::StringLiterals;

FlatpakSource::FlatpakSource(const Flatpak::Paths &paths)
    : m_paths(paths)
{
}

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

QString FlatpakSource::iconSource(const Package &package) const
{
    // Flathub names each app's cached icon after its id.
    for (const int size : {128, 64}) {
        const QString path = m_paths.activeAppstreamFolder() + u"/icons/%1x%1/"_s.arg(size) + package.id + u".png"_s;
        if (QFileInfo::exists(path)) {
            return QUrl::fromLocalFile(path).toString();
        }
    }
    // An app's exported icons only start with its id: LibreOffice's are
    // org.libreoffice.LibreOffice.startcenter and the like.
    const QSettings menuEntry(m_paths.exportsFolder + u"/share/applications/"_s + package.id + u".desktop"_s, QSettings::IniFormat);
    const QString iconName = menuEntry.value(u"Desktop Entry/Icon"_s).toString();
    return iconName.isEmpty() ? package.id : iconName;
}

bool FlatpakSource::isInstalled() const
{
    return true;
}

std::unique_ptr<SearchJob> FlatpakSource::createSearchJob(const QString &term) const
{
    return std::make_unique<Flatpak::SearchJob>(term, m_paths);
}

std::unique_ptr<InfoJob> FlatpakSource::createInfoJob(const Package &package) const
{
    return std::make_unique<Flatpak::InfoJob>(package, m_paths);
}

std::unique_ptr<ListInstalledJob> FlatpakSource::createListInstalledJob() const
{
    return std::make_unique<Flatpak::ListInstalledJob>(m_paths);
}

std::unique_ptr<ListFeaturedJob> FlatpakSource::createListFeaturedJob(const QStringList &ids) const
{
    return std::make_unique<Flatpak::ListFeaturedJob>(ids, m_paths);
}

std::unique_ptr<Job> FlatpakSource::createInstallJob(const Package &package) const
{
    return std::make_unique<Flatpak::InstallJob>(package, m_paths);
}

std::unique_ptr<Job> FlatpakSource::createUninstallJob(const Package &package) const
{
    return std::make_unique<Flatpak::UninstallJob>(package, m_paths);
}

std::unique_ptr<Job> FlatpakSource::createUpdateJob() const
{
    return std::make_unique<Flatpak::UpdateJob>(m_paths);
}
