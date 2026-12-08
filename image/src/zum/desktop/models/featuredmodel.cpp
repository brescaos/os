#include "featuredmodel.h"

#include "../../lib/packages/featuredlist.h"
#include "../../lib/sources/sources.h"

#include <QUrl>

using namespace Qt::StringLiterals;

namespace
{

const QList<int> taskRoles{FeaturedModel::IsQueuedRole, FeaturedModel::TaskActionRole, FeaturedModel::IsTaskRunningRole, FeaturedModel::TaskPercentRole};

}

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
    load(Sources::find(source)->createListFeaturedJob(Featured::ids(source)).release());
}

bool FeaturedModel::isSourceUsed() const
{
    const Source *source = Sources::find(m_source);
    return source && source->isUsed();
}

bool FeaturedModel::isLoading() const
{
    return m_job;
}

QString FeaturedModel::errorText() const
{
    return m_errorText;
}

TaskQueue *FeaturedModel::taskQueue() const
{
    return m_taskQueue;
}

void FeaturedModel::setTaskQueue(TaskQueue *taskQueue)
{
    if (taskQueue == m_taskQueue) {
        return;
    }
    if (m_taskQueue) {
        m_taskQueue->disconnect(this);
    }
    m_taskQueue = taskQueue;
    if (m_taskQueue) {
        connect(m_taskQueue, &TaskQueue::packageChanged, this, [this](const QString &source, const QString &packageId) {
            const int row = rowOf(source, packageId);
            if (row >= 0) {
                Q_EMIT dataChanged(index(row), index(row), taskRoles);
            }
        });
        connect(m_taskQueue, &TaskQueue::installed, this, [this](const QString &source, const QString &packageId) {
            setInstalled(source, packageId, true);
        });
        connect(m_taskQueue, &TaskQueue::uninstalled, this, [this](const QString &source, const QString &packageId) {
            setInstalled(source, packageId, false);
        });
    }
    Q_EMIT taskQueueChanged();
    if (!m_packages.isEmpty()) {
        Q_EMIT dataChanged(index(0), index(m_packages.size() - 1), taskRoles);
    }
}

int FeaturedModel::rowOf(const QString &source, const QString &packageId) const
{
    for (int row = 0; row < m_packages.size(); ++row) {
        const Package &package = m_packages.at(row).package;
        if (package.source == source && package.id == packageId) {
            return row;
        }
    }
    return -1;
}

void FeaturedModel::setInstalled(const QString &source, const QString &packageId, bool isInstalled)
{
    const int row = rowOf(source, packageId);
    if (row < 0) {
        return;
    }
    m_packages[row].isInstalled = isInstalled;
    Q_EMIT dataChanged(index(row), index(row), {IsInstalledRole});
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
    case IsQueuedRole:
        return m_taskQueue && m_taskQueue->contains(featured.package.source, featured.package.id);
    case TaskActionRole:
        return int(m_taskQueue ? m_taskQueue->action(featured.package.source, featured.package.id) : TaskQueue::Install);
    case IsTaskRunningRole:
        return m_taskQueue && m_taskQueue->isRunning(featured.package.source, featured.package.id);
    case TaskPercentRole:
        return m_taskQueue ? m_taskQueue->percent(featured.package.source, featured.package.id) : -1;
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
        {IsQueuedRole, "isQueued"},
        {TaskActionRole, "taskAction"},
        {IsTaskRunningRole, "isTaskRunning"},
        {TaskPercentRole, "taskPercent"},
    };
}
