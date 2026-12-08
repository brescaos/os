#include "installedmodel.h"

#include "../../lib/sources/sources.h"

#include <QCollator>

#include <algorithm>

bool InstalledModel::isLoading() const
{
    return !m_jobs.isEmpty();
}

QStringList InstalledModel::errorTexts() const
{
    return m_errorTexts.values();
}

QString InstalledModel::filterText() const
{
    return m_filterText;
}

void InstalledModel::setFilterText(const QString &filterText)
{
    if (filterText == m_filterText) {
        return;
    }
    m_filterText = filterText;
    Q_EMIT filterTextChanged();
    updateRows();
}

InstalledModel::Kind InstalledModel::kind() const
{
    return m_kind;
}

void InstalledModel::setKind(Kind kind)
{
    if (kind == m_kind) {
        return;
    }
    m_kind = kind;
    Q_EMIT kindChanged();
    updateRows();
}

TaskQueue *InstalledModel::taskQueue() const
{
    return m_taskQueue;
}

void InstalledModel::setTaskQueue(TaskQueue *taskQueue)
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
                Q_EMIT dataChanged(index(row), index(row), {IsQueuedRole, IsTaskRunningRole, IsTaskCancellableRole, TaskPercentRole});
            }
        });
        // Uninstalled: it leaves the list, without asking its source again.
        // Only its row is removed: a reset (updateRows()) would scroll the
        // list back to its top.
        connect(m_taskQueue, &TaskQueue::uninstalled, this, [this](const QString &source, const QString &packageId) {
            m_packages.removeIf([&](const Package &package) {
                return package.source == source && package.id == packageId;
            });
            const int row = rowOf(source, packageId);
            if (row < 0) {
                return;
            }
            beginRemoveRows({}, row, row);
            m_rows.removeAt(row);
            endRemoveRows();
        });
        // Installed: its source is listed again, which shows it, with its
        // version. Only its rows change, but the list is reset: as a filter's
        // change, it scrolls back to its top.
        connect(m_taskQueue, &TaskQueue::installed, this, [this](const QString &sourceId) {
            if (const Source *source = Sources::find(sourceId)) {
                load(sourceId, createListInstalledJob(*source));
            }
        });
    }
    Q_EMIT taskQueueChanged();
    if (!m_rows.isEmpty()) {
        Q_EMIT dataChanged(index(0), index(m_rows.size() - 1), {IsQueuedRole, IsTaskRunningRole, IsTaskCancellableRole, TaskPercentRole});
    }
}

void InstalledModel::load(const QString &sourceId, ListInstalledJob *job)
{
    m_jobs.insert(sourceId, job);
    connect(job, &KJob::result, this, [this, sourceId, job] {
        // Another job of its source started after it: that one's result counts.
        if (m_jobs.value(sourceId) != job) {
            return;
        }
        m_jobs.remove(sourceId);
        if (job->error()) {
            m_errorTexts.insert(sourceId, job->errorText());
            Q_EMIT errorTextsChanged();
        } else {
            if (m_errorTexts.remove(sourceId) > 0) {
                Q_EMIT errorTextsChanged();
            }
            m_packages.removeIf([&](const Package &package) {
                return package.source == sourceId;
            });
            m_packages << job->packages();
            QCollator collator;
            collator.setCaseSensitivity(Qt::CaseInsensitive);
            std::stable_sort(m_packages.begin(), m_packages.end(), [&collator](const Package &a, const Package &b) {
                return collator.compare(a.name, b.name) < 0;
            });
            updateRows();
        }
        Q_EMIT isLoadingChanged();
    });
    job->start();
    Q_EMIT isLoadingChanged();
}

ListInstalledJob *InstalledModel::createListInstalledJob(const Source &source)
{
    return source.createListInstalledJob().release();
}

int InstalledModel::rowOf(const QString &source, const QString &packageId) const
{
    for (int row = 0; row < m_rows.size(); ++row) {
        if (m_rows.at(row).source == source && m_rows.at(row).id == packageId) {
            return row;
        }
    }
    return -1;
}

void InstalledModel::updateRows()
{
    beginResetModel();
    m_rows.clear();
    for (const Package &package : std::as_const(m_packages)) {
        const bool isTool = Sources::find(package.source)->kind() == Source::Kind::TerminalTool;
        if ((m_kind == Apps && isTool) || (m_kind == Tools && !isTool)) {
            continue;
        }
        if (package.name.contains(m_filterText, Qt::CaseInsensitive) || package.id.contains(m_filterText, Qt::CaseInsensitive)) {
            m_rows << package;
        }
    }
    endResetModel();
}

int InstalledModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant InstalledModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const Package &package = m_rows.at(index.row());
    switch (role) {
    case SourceRole:
        return package.source;
    case PackageIdRole:
        return package.id;
    case NameRole:
        return package.name;
    case VersionRole:
        return package.version;
    case DescriptionRole:
        return package.description;
    case IconSourceRole:
        return Sources::find(package.source)->iconSource(package);
    case IsQueuedRole:
        return m_taskQueue && m_taskQueue->contains(package.source, package.id);
    case IsTaskRunningRole:
        return m_taskQueue && m_taskQueue->isRunning(package.source, package.id);
    case IsTaskCancellableRole:
        return m_taskQueue && m_taskQueue->isCancellable(package.source, package.id);
    case TaskPercentRole:
        return m_taskQueue ? m_taskQueue->percent(package.source, package.id) : -1;
    }
    return {};
}

QHash<int, QByteArray> InstalledModel::roleNames() const
{
    return {
        {SourceRole, "source"},
        {PackageIdRole, "packageId"},
        {NameRole, "name"},
        {VersionRole, "version"},
        {DescriptionRole, "description"},
        {IconSourceRole, "iconSource"},
        {IsQueuedRole, "isQueued"},
        {IsTaskRunningRole, "isTaskRunning"},
        {IsTaskCancellableRole, "isTaskCancellable"},
        {TaskPercentRole, "taskPercent"},
    };
}

void InstalledModel::classBegin()
{
}

void InstalledModel::componentComplete()
{
    for (const Source *source : Sources::used()) {
        load(source->id(), createListInstalledJob(*source));
    }
}
