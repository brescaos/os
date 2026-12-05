#include "installedmodel.h"

#include "../../lib/sources/sources.h"

#include <QCollator>

#include <algorithm>

bool InstalledModel::isLoading() const
{
    return m_runningJobs > 0;
}

QStringList InstalledModel::errorTexts() const
{
    return m_errorTexts;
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
                Q_EMIT dataChanged(index(row), index(row), {IsQueuedRole, TaskPercentRole});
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
    }
    Q_EMIT taskQueueChanged();
    if (!m_rows.isEmpty()) {
        Q_EMIT dataChanged(index(0), index(m_rows.size() - 1), {IsQueuedRole, TaskPercentRole});
    }
}

void InstalledModel::load(const QList<ListInstalledJob *> &jobs)
{
    for (ListInstalledJob *job : jobs) {
        ++m_runningJobs;
        connect(job, &KJob::result, this, [this, job] {
            if (job->error()) {
                m_errorTexts << job->errorText();
                Q_EMIT errorTextsChanged();
            } else {
                m_packages << job->packages();
                QCollator collator;
                collator.setCaseSensitivity(Qt::CaseInsensitive);
                std::stable_sort(m_packages.begin(), m_packages.end(), [&collator](const Package &a, const Package &b) {
                    return collator.compare(a.name, b.name) < 0;
                });
                updateRows();
            }
            --m_runningJobs;
            Q_EMIT isLoadingChanged();
        });
        job->start();
    }
    Q_EMIT isLoadingChanged();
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
        return Sources::find(package.source)->themeIconName(package);
    case IsQueuedRole:
        return m_taskQueue && m_taskQueue->contains(package.source, package.id);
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
        {TaskPercentRole, "taskPercent"},
    };
}

void InstalledModel::classBegin()
{
}

void InstalledModel::componentComplete()
{
    QList<ListInstalledJob *> jobs;
    for (const Source *source : Sources::used()) {
        jobs << source->createListInstalledJob().release();
    }
    load(jobs);
}
