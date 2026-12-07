#include "taskqueue.h"

#include <KLocalizedString>

#include <QJsonDocument>
#include <QJsonObject>

#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{

// The sentence for action failing on the package called name, with zum's
// error after it if there's one.
QString failedText(TaskQueue::Action action, const QString &name, const QString &zumError)
{
    if (action == TaskQueue::Install) {
        return zumError.isEmpty() ? i18nc("@info", "%1 couldn't be installed.", name)
                                  : i18nc("@info, %2 is zum's error", "%1 couldn't be installed: %2", name, zumError);
    }
    return zumError.isEmpty() ? i18nc("@info", "%1 couldn't be uninstalled.", name)
                              : i18nc("@info, %2 is zum's error", "%1 couldn't be uninstalled: %2", name, zumError);
}

}

TaskQueue::TaskQueue(QObject *parent)
    : TaskQueue({u"/usr/bin/pkexec"_s, u"/usr/bin/zum"_s}, parent)
{
}

TaskQueue::TaskQueue(const QStringList &zumCommand, QObject *parent)
    : QAbstractListModel(parent)
    , m_zumCommand(zumCommand)
{
}

TaskQueue::~TaskQueue()
{
    // Zum quits only once its task ends (Main.qml); if it ends otherwise,
    // the task still goes on (Atomicity). Its zum runs as root: it can't be
    // stopped from here, and QProcess's destructor would try, then wait for
    // it, up to 30 s. Left, never deleted, it finishes the task; what it
    // writes then is lost (zum install and zum uninstall --format=json
    // survive that).
    if (m_zum) {
        m_zum->setParent(nullptr);
    }
}

void TaskQueue::enqueue(TaskQueue::Action action, const TaskPackage &package)
{
    if (rowOf(package.source, package.packageId) >= 0) {
        return;
    }
    beginInsertRows({}, m_entries.size(), m_entries.size());
    m_entries.append({.action = action, .package = package, .isRunning = false, .percent = -1});
    endInsertRows();
    Q_EMIT countChanged();
    Q_EMIT packageChanged(package.source, package.packageId);
    startNext();
}

void TaskQueue::clearWaiting()
{
    // The one running, while there's one, is the first.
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
        Q_EMIT packageChanged(entry.package.source, entry.package.packageId);
    }
}

void TaskQueue::cancel(const QString &source, const QString &packageId)
{
    const int row = rowOf(source, packageId);
    if (row < 0 || m_entries.at(row).isRunning) {
        return;
    }
    beginRemoveRows({}, row, row);
    m_entries.removeAt(row);
    endRemoveRows();
    Q_EMIT countChanged();
    Q_EMIT packageChanged(source, packageId);
}

bool TaskQueue::contains(const QString &source, const QString &packageId) const
{
    return rowOf(source, packageId) >= 0;
}

int TaskQueue::percent(const QString &source, const QString &packageId) const
{
    const int row = rowOf(source, packageId);
    return row < 0 ? -1 : m_entries.at(row).percent;
}

bool TaskQueue::isRunning(const QString &source, const QString &packageId) const
{
    const int row = rowOf(source, packageId);
    return row >= 0 && m_entries.at(row).isRunning;
}

TaskQueue::Action TaskQueue::action(const QString &source, const QString &packageId) const
{
    const int row = rowOf(source, packageId);
    return row < 0 ? Install : m_entries.at(row).action;
}

int TaskQueue::rowOf(const QString &source, const QString &packageId) const
{
    for (int row = 0; row < m_entries.size(); ++row) {
        if (m_entries.at(row).package.source == source && m_entries.at(row).package.packageId == packageId) {
            return row;
        }
    }
    return -1;
}

void TaskQueue::startNext()
{
    if (m_zum || m_entries.isEmpty()) {
        return;
    }
    Entry &entry = m_entries.first();
    entry.isRunning = true;
    Q_EMIT dataChanged(index(0), index(0), {IsRunningRole});
    Q_EMIT packageChanged(entry.package.source, entry.package.packageId);

    m_hasResult = false;
    m_resultError.clear();
    m_hasFailedToStart = false;
    m_zum = new QProcess(this);
    connect(m_zum, &QProcess::readyReadStandardOutput, this, &TaskQueue::readResultLines);
    connect(m_zum, &QProcess::finished, this, &TaskQueue::finishTask);
    connect(m_zum, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        // Otherwise finished follows.
        if (error == QProcess::FailedToStart) {
            m_hasFailedToStart = true;
            finishTask(-1, QProcess::CrashExit);
        }
    });
    // A session of its own, as Command's: the signals of the terminal Zum
    // was started from (Ctrl+C, closing it) don't reach it, so the task
    // goes on to its end.
    m_zum->setChildProcessModifier([] {
        setsid();
    });
    const QString zumCommand = entry.action == Install ? u"install"_s : u"uninstall"_s;
    m_zum->start(m_zumCommand.first(),
                 m_zumCommand.mid(1)
                     + QStringList{zumCommand, u"--yes"_s, u"--format=json"_s, u"--"_s + entry.package.source, u"--"_s, entry.package.packageId});
}

void TaskQueue::readResultLines()
{
    const QString resultKey = m_entries.first().action == Install ? u"installed_at"_s : u"uninstalled_at"_s;
    while (m_zum->canReadLine()) {
        const QJsonObject line = QJsonDocument::fromJson(m_zum->readLine()).object();
        if (line.contains(u"percent"_s)) {
            Entry &entry = m_entries.first();
            const int percent = qBound(0, line.value(u"percent"_s).toInt(), 100);
            if (percent != entry.percent) {
                entry.percent = percent;
                Q_EMIT dataChanged(index(0), index(0), {PercentRole});
                Q_EMIT packageChanged(entry.package.source, entry.package.packageId);
            }
        } else if (line.contains(resultKey)) {
            m_hasResult = true;
            m_resultError = line.value(u"error"_s).toString();
        }
    }
}

void TaskQueue::finishTask(int exitCode, QProcess::ExitStatus exitStatus)
{
    readResultLines();
    const bool hasSucceeded = m_hasResult && m_resultError.isEmpty();
    const QString errorText = hasSucceeded ? QString() : failureText(exitCode, exitStatus);
    m_zum->deleteLater();
    m_zum.clear();

    beginRemoveRows({}, 0, 0);
    const Entry entry = m_entries.takeFirst();
    endRemoveRows();
    Q_EMIT countChanged();
    if (hasSucceeded && entry.action == Install) {
        Q_EMIT installed(entry.package.source, entry.package.packageId);
    } else if (hasSucceeded) {
        Q_EMIT uninstalled(entry.package.source, entry.package.packageId);
    } else if (!errorText.isEmpty()) {
        Q_EMIT failed(errorText);
    }
    Q_EMIT packageChanged(entry.package.source, entry.package.packageId);
    startNext();
}

QString TaskQueue::failureText(int exitCode, QProcess::ExitStatus exitStatus) const
{
    const Entry &entry = m_entries.first();
    // The task itself failed: its error only says so (the why is in zum's
    // log, the journal).
    if (m_hasResult || m_hasFailedToStart || exitStatus != QProcess::NormalExit) {
        return failedText(entry.action, entry.package.name, {});
    }
    // pkexec: its dialog was dismissed.
    if (exitCode == 126) {
        return {};
    }
    const QStringList lines = QString::fromUtf8(m_zum->readAllStandardError()).split(u'\n');
    // pkexec refuses with 127 for several reasons (no authentication agent,
    // a program it can't run, its SHELL and XAUTHORITY checks, a dead
    // parent); only this line, never translated, is zum.rules refusing:
    // not an administrator at the computer.
    if (exitCode == 127 && lines.contains(u"Error executing command as another user: Not authorized"_s)) {
        return entry.action == Install
            ? i18nc("@info", "%1 couldn't be installed: only administrators can install apps and terminal tools.", entry.package.name)
            : i18nc("@info", "%1 couldn't be uninstalled: only administrators can uninstall apps and terminal tools.", entry.package.name);
    }
    // zum failed before its task: "zum: <why>", its last line of that kind.
    for (auto line = lines.crbegin(); line != lines.crend(); ++line) {
        if (line->startsWith(u"zum: "_s)) {
            return failedText(entry.action, entry.package.name, line->mid(5));
        }
    }
    return failedText(entry.action, entry.package.name, {});
}

int TaskQueue::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariant TaskQueue::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case SourceRole:
        return entry.package.source;
    case PackageIdRole:
        return entry.package.packageId;
    case NameRole:
        return entry.package.name;
    case VersionRole:
        return entry.package.version;
    case DescriptionRole:
        return entry.package.description;
    case IconSourceRole:
        return entry.package.iconSource;
    case ActionRole:
        return int(entry.action);
    case IsRunningRole:
        return entry.isRunning;
    case PercentRole:
        return entry.percent;
    }
    return {};
}

QHash<int, QByteArray> TaskQueue::roleNames() const
{
    return {
        {SourceRole, "source"},
        {PackageIdRole, "packageId"},
        {NameRole, "name"},
        {VersionRole, "version"},
        {DescriptionRole, "description"},
        {IconSourceRole, "iconSource"},
        {ActionRole, "taskAction"},
        {IsRunningRole, "isRunning"},
        {PercentRole, "percent"},
    };
}
