#include "installedmodel.h"

#include "../../lib/core/settings.h"
#include "../../lib/sources/brew/jobs/listinstalledjob.h"
#include "../../lib/sources/flatpak/jobs/listinstalledjob.h"

#include <QCollator>

#include <algorithm>

using namespace Qt::StringLiterals;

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
                std::stable_sort(m_packages.begin(), m_packages.end(), [&collator](const SearchResult &a, const SearchResult &b) {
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

void InstalledModel::updateRows()
{
    beginResetModel();
    m_rows.clear();
    for (const SearchResult &package : std::as_const(m_packages)) {
        const bool isTool = package.source == u"brew"_s;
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
    const SearchResult &package = m_rows.at(index.row());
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
        return package.source == u"flatpak"_s ? package.id : QString();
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
    };
}

void InstalledModel::classBegin()
{
}

void InstalledModel::componentComplete()
{
    QList<ListInstalledJob *> jobs;
    if (Settings::isSourceEnabled(u"flatpak"_s)) {
        jobs << new Flatpak::ListInstalledJob;
    }
    if (Brew::isInstalled() && Settings::isSourceEnabled(u"brew"_s)) {
        jobs << new Brew::ListInstalledJob;
    }
    load(jobs);
}
