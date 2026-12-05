#include "installqueue.h"

#include <KLocalizedString>

#include <QJsonDocument>
#include <QJsonObject>

#include <unistd.h>

using namespace Qt::StringLiterals;

InstallQueue::InstallQueue(QObject *parent)
    : InstallQueue({u"/usr/bin/pkexec"_s, u"/usr/bin/zum"_s}, parent)
{
}

InstallQueue::InstallQueue(const QStringList &zumCommand, QObject *parent)
    : QAbstractListModel(parent)
    , m_zumCommand(zumCommand)
{
}

InstallQueue::~InstallQueue()
{
    // Zum quits only once its install ends (Main.qml); if it ends otherwise,
    // the install still goes on (Atomicity). Its zum runs as root: it can't
    // be stopped from here, and QProcess's destructor would try, then wait
    // for it, up to 30 s. Left, never deleted, it finishes the install;
    // what it writes then is lost (zum install --format=json survives that).
    if (m_zum) {
        m_zum->setParent(nullptr);
    }
}

void InstallQueue::enqueue(const QString &source, const QString &packageId, const QString &name)
{
    if (rowOf(source, packageId) >= 0) {
        return;
    }
    beginInsertRows({}, m_entries.size(), m_entries.size());
    m_entries.append({.source = source, .packageId = packageId, .name = name, .isInstalling = false, .percent = -1});
    endInsertRows();
    Q_EMIT countChanged();
    Q_EMIT packageChanged(source, packageId);
    startNext();
}

void InstallQueue::clearWaiting()
{
    // The one installing, while there's one, is the first.
    const int firstWaiting = m_zum ? 1 : 0;
    if (m_entries.size() <= firstWaiting) {
        return;
    }
    beginRemoveRows({}, firstWaiting, m_entries.size() - 1);
    const QList<Entry> waiting = m_entries.mid(firstWaiting);
    m_entries.resize(firstWaiting);
    endRemoveRows();
    Q_EMIT countChanged();
    for (const Entry &entry : waiting) {
        Q_EMIT packageChanged(entry.source, entry.packageId);
    }
}

bool InstallQueue::contains(const QString &source, const QString &packageId) const
{
    return rowOf(source, packageId) >= 0;
}

int InstallQueue::percent(const QString &source, const QString &packageId) const
{
    const int row = rowOf(source, packageId);
    return row < 0 ? -1 : m_entries.at(row).percent;
}

int InstallQueue::rowOf(const QString &source, const QString &packageId) const
{
    for (int row = 0; row < m_entries.size(); ++row) {
        if (m_entries.at(row).source == source && m_entries.at(row).packageId == packageId) {
            return row;
        }
    }
    return -1;
}

void InstallQueue::startNext()
{
    if (m_zum || m_entries.isEmpty()) {
        return;
    }
    Entry &entry = m_entries.first();
    entry.isInstalling = true;
    Q_EMIT dataChanged(index(0), index(0), {IsInstallingRole});
    Q_EMIT packageChanged(entry.source, entry.packageId);

    m_hasResult = false;
    m_resultError.clear();
    m_hasFailedToStart = false;
    m_zum = new QProcess(this);
    connect(m_zum, &QProcess::readyReadStandardOutput, this, &InstallQueue::readResultLines);
    connect(m_zum, &QProcess::finished, this, &InstallQueue::finishInstall);
    connect(m_zum, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        // Otherwise finished follows.
        if (error == QProcess::FailedToStart) {
            m_hasFailedToStart = true;
            finishInstall(-1, QProcess::CrashExit);
        }
    });
    // A session of its own, as Command's: the signals of the terminal Zum
    // was started from (Ctrl+C, closing it) don't reach it, so the install
    // goes on to its end.
    m_zum->setChildProcessModifier([] {
        setsid();
    });
    m_zum->start(m_zumCommand.first(),
                 m_zumCommand.mid(1)
                     + QStringList{u"install"_s, u"--yes"_s, u"--format=json"_s, u"--"_s + entry.source, u"--"_s, entry.packageId});
}

void InstallQueue::readResultLines()
{
    while (m_zum->canReadLine()) {
        const QJsonObject line = QJsonDocument::fromJson(m_zum->readLine()).object();
        if (line.contains(u"percent"_s)) {
            Entry &entry = m_entries.first();
            const int percent = qBound(0, line.value(u"percent"_s).toInt(), 100);
            if (percent != entry.percent) {
                entry.percent = percent;
                Q_EMIT dataChanged(index(0), index(0), {PercentRole});
                Q_EMIT packageChanged(entry.source, entry.packageId);
            }
        } else if (line.contains(u"installed_at"_s)) {
            m_hasResult = true;
            m_resultError = line.value(u"error"_s).toString();
        }
    }
}

void InstallQueue::finishInstall(int exitCode, QProcess::ExitStatus exitStatus)
{
    readResultLines();
    const bool isInstalled = m_hasResult && m_resultError.isEmpty();
    const QString errorText = isInstalled ? QString() : failureText(exitCode, exitStatus);
    m_zum->deleteLater();
    m_zum.clear();

    beginRemoveRows({}, 0, 0);
    const Entry entry = m_entries.takeFirst();
    endRemoveRows();
    Q_EMIT countChanged();
    if (isInstalled) {
        Q_EMIT installed(entry.source, entry.packageId);
    } else if (!errorText.isEmpty()) {
        Q_EMIT failed(errorText);
    }
    Q_EMIT packageChanged(entry.source, entry.packageId);
    startNext();
}

QString InstallQueue::failureText(int exitCode, QProcess::ExitStatus exitStatus) const
{
    const QString name = m_entries.first().name;
    // The install itself failed: its error only says so (the why is in
    // zum's log, the journal).
    if (m_hasResult || m_hasFailedToStart || exitStatus != QProcess::NormalExit) {
        return i18nc("@info", "%1 couldn't be installed.", name);
    }
    // pkexec: its dialog was dismissed (126), or not allowed (127): not an administrator (zum.rules).
    if (exitCode == 126) {
        return {};
    }
    if (exitCode == 127) {
        return i18nc("@info", "%1 couldn't be installed: only administrators can install apps and terminal tools.", name);
    }
    // zum failed before installing: "zum: <why>", its last line of that kind.
    const QStringList lines = QString::fromUtf8(m_zum->readAllStandardError()).split(u'\n');
    for (auto line = lines.crbegin(); line != lines.crend(); ++line) {
        if (line->startsWith(u"zum: "_s)) {
            return i18nc("@info, %2 is zum's error", "%1 couldn't be installed: %2", name, line->mid(5));
        }
    }
    return i18nc("@info", "%1 couldn't be installed.", name);
}

int InstallQueue::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariant InstallQueue::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case SourceRole:
        return entry.source;
    case PackageIdRole:
        return entry.packageId;
    case NameRole:
        return entry.name;
    case IsInstallingRole:
        return entry.isInstalling;
    case PercentRole:
        return entry.percent;
    }
    return {};
}

QHash<int, QByteArray> InstallQueue::roleNames() const
{
    return {
        {SourceRole, "source"},
        {PackageIdRole, "packageId"},
        {NameRole, "name"},
        {IsInstallingRole, "isInstalling"},
        {PercentRole, "percent"},
    };
}
