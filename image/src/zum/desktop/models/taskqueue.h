// The installs and uninstalls asked for in the app, its tasks, one at a
// time, first asked first: each is zum install or zum uninstall
// --format=json as root through pkexec (polkit asks an administrator for
// their own password, kept 5 minutes, and refuses anyone else:
// polkit/zum.rules), its progress and result read from its JSON Lines
// (cli/output/installjson.h). One queue for both, since zum runs one at a
// time (cli/core/lock.h); one waiting in the queue can be cancelled, not one
// whose zum started. Its rows, the one started first, then those waiting in
// the queue, are for a list of them: the Installed page shows its installs
// (InstallTasksModel).
#pragma once

#include "taskpackage.h"

#include <QAbstractListModel>
#include <QPointer>
#include <QProcess>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class TaskQueue : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    // What a task does to its package.
    enum Action {
        Install,
        Uninstall,
    };
    Q_ENUM(Action)

    enum Role {
        // Its package as its page or row showed it, a field each
        // (TaskPackage).
        SourceRole = Qt::UserRole + 1,
        PackageIdRole,
        NameRole,
        VersionRole,
        DescriptionRole,
        IconSourceRole,
        // Its Action; "taskAction" in QML, where a button's action is its own.
        ActionRole,
        // Whether it runs: its zum said its first phase, so it has zum's
        // lock and works. Else it waits: in the queue, or its zum for
        // polkit's password or for another zum.
        IsRunningRole,
        // Whether it can be cancelled: it waits in the queue, its zum not
        // started.
        IsCancellableRole,
        // 0 to 100; -1 while it's unknown: waiting, or running before zum
        // says one (Homebrew never does).
        PercentRole,
    };

    // Runs pkexec /usr/bin/zum.
    explicit TaskQueue(QObject *parent = nullptr);
    // Runs zumCommand, a program and its first arguments (a test's fake
    // pkexec), followed by install or uninstall, then --yes --format=json
    // --<source> -- <id>.
    explicit TaskQueue(const QStringList &zumCommand, QObject *parent = nullptr);
    // Leaves the zum running, to its end.
    ~TaskQueue() override;

    // Adds the package's task last, the package as its page or row shows
    // it, unless the package already has one here (whatever its action); it
    // starts at once if nothing runs.
    Q_INVOKABLE void enqueue(TaskQueue::Action action, const TaskPackage &package);
    // Removes those waiting in the queue; the one started goes on (quitting,
    // Main.qml).
    Q_INVOKABLE void clearWaiting();
    // Takes the package's task out of the queue if it waits there. One started
    // goes on, as clearWaiting()'s: its zum runs as root and can't be stopped
    // from here. Nothing happens if the package has no task in the queue.
    Q_INVOKABLE void cancel(const QString &source, const QString &packageId);
    // Whether the package's task is waiting or running.
    bool contains(const QString &source, const QString &packageId) const;
    // The percent of the package's task (PercentRole); -1 also when the
    // package has no task in the queue.
    int percent(const QString &source, const QString &packageId) const;
    // Whether the package's task runs (IsRunningRole); false while it waits,
    // and when the package has no task in the queue.
    bool isRunning(const QString &source, const QString &packageId) const;
    // Whether the package's task can be cancelled (IsCancellableRole); false
    // when the package has no task in the queue.
    bool isCancellable(const QString &source, const QString &packageId) const;
    // What the package's task does (Action); Install when the package has no
    // task in the queue.
    Action action(const QString &source, const QString &packageId) const;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void countChanged();
    // The package's task was added, started, began running, its percent
    // changed or it left the queue.
    void packageChanged(const QString &source, const QString &packageId);
    // It's installed (or already was), and its task leaves the queue.
    void installed(const QString &source, const QString &packageId);
    // It's uninstalled, and its task leaves the queue.
    void uninstalled(const QString &source, const QString &packageId);
    // A task failed: errorText, a sentence to show, says which package, what
    // failed and, if zum said, why. Not when polkit's password dialog was
    // dismissed: the task just leaves the queue.
    void failed(const QString &errorText);

private:
    struct Entry {
        Action action = Install;
        TaskPackage package;
        // Its zum was started: it can't be cancelled any more.
        bool hasStarted = false;
        // Its zum said its first phase (IsRunningRole).
        bool isRunning = false;
        int percent = -1;
    };

    // The row of the package; -1 if it isn't here.
    int rowOf(const QString &source, const QString &packageId) const;
    // Runs the first entry's task, if there's one and nothing runs.
    void startNext();
    // Handles the lines zum has printed so far.
    void readResultLines();
    // The first entry leaves the queue, with what its zum said, and the next starts.
    void finishTask(int exitCode, QProcess::ExitStatus exitStatus);
    // Why the first entry's task failed, a sentence; empty if it was dismissed.
    QString failureText(int exitCode, QProcess::ExitStatus exitStatus) const;

    QStringList m_zumCommand;
    QList<Entry> m_entries;
    // The first entry's zum, while it runs.
    QPointer<QProcess> m_zum;
    // What it said last: whether it printed its result, and its error.
    bool m_hasResult = false;
    QString m_resultError;
    // Why it failed before its task, if it said: its JSON error without a
    // result.
    QString m_errorBeforeTask;
    // FailedToStart: no finished() follows.
    bool m_hasFailedToStart = false;
};
