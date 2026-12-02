#include "featuredmodel.h"

#include "../../lib/core/settings.h"
#include "../../lib/packages/featuredlist.h"
#include "../../lib/sources/brew/jobs/listfeaturedjob.h"
#include "../../lib/sources/flatpak/jobs/listfeaturedjob.h"

#include <QUrl>

using namespace Qt::StringLiterals;

QString FeaturedModel::source() const
{
    return m_source;
}

void FeaturedModel::setSource(const QString &source)
{
    if (source == m_source) {
        return;
    }
    m_source = source;
    Q_EMIT sourceChanged();
    if (!isSourceUsed()) {
        return;
    }
    const QStringList ids = Featured::ids(source);
    if (source == u"brew"_s) {
        load(new Brew::ListFeaturedJob(ids));
    } else {
        load(new Flatpak::ListFeaturedJob(ids));
    }
}

bool FeaturedModel::isSourceUsed() const
{
    if (m_source == u"brew"_s && !Brew::isInstalled()) {
        return false;
    }
    return !m_source.isEmpty() && Settings::isSourceEnabled(m_source);
}

bool FeaturedModel::isLoading() const
{
    return m_job;
}

QString FeaturedModel::errorText() const
{
    return m_errorText;
}

void FeaturedModel::load(ListFeaturedJob *job)
{
    m_job = job;
    Q_EMIT isLoadingChanged();
    connect(job, &KJob::result, this, [this, job] {
        if (job->error()) {
            m_errorText = job->errorText();
            Q_EMIT errorTextChanged();
        } else {
            beginResetModel();
            m_packages = job->packages();
            endResetModel();
        }
        // A finished job deletes itself.
        m_job.clear();
        Q_EMIT isLoadingChanged();
    });
    job->start();
}

int FeaturedModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_packages.size();
}

QVariant FeaturedModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const FeaturedPackage &featured = m_packages.at(index.row());
    switch (role) {
    case PackageIdRole:
        return featured.package.id;
    case NameRole:
        return featured.package.name;
    case DescriptionRole:
        return featured.package.description;
    case IconSourceRole:
        return featured.iconPath.isEmpty() ? QUrl() : QUrl::fromLocalFile(featured.iconPath);
    case IsInstalledRole:
        return featured.isInstalled;
    }
    return {};
}

QHash<int, QByteArray> FeaturedModel::roleNames() const
{
    return {
        {PackageIdRole, "packageId"},
        {NameRole, "name"},
        {DescriptionRole, "description"},
        {IconSourceRole, "iconSource"},
        {IsInstalledRole, "isInstalled"},
    };
}
