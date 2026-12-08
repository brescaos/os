// What a package's page (qml/PackagePage.qml) shows of it: its source, id,
// name and description, as the card that opens it has them, and, once its
// source's InfoJob (infojob.h) has run in the background, the rest.
// Whether its install or uninstall is waiting or running in the app's
// TaskQueue, its action, whether it runs and its percent; installed or not as
// those end, even if its job read it before and finishes after (installed,
// its version the one it installed: the catalog's).
#pragma once

#include "../../lib/jobs/infojob.h"
#include "taskqueue.h"

#include <QObject>
#include <QPointer>
#include <QQmlParserStatus>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

#include <optional>

class PackageDetails : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    QML_ELEMENT
    // Set where it's declared, before its job starts.
    // brew or flatpak.
    Q_PROPERTY(QString source MEMBER m_source NOTIFY packageChanged)
    Q_PROPERTY(QString packageId MEMBER m_packageId NOTIFY packageChanged)
    Q_PROPERTY(QString name MEMBER m_name NOTIFY packageChanged)
    // Replaced by the source's, if it says one.
    Q_PROPERTY(QString description MEMBER m_description NOTIFY packageChanged)

    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)
    // Why the job failed; empty if it didn't.
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)

    // What the job found (PackageInfo); empty, or false, until then.
    Q_PROPERTY(QString version READ version NOTIFY infoChanged)
    // These three: what its last task that ended since the job started left,
    // over what the job found (installed: the catalog's version, no update).
    Q_PROPERTY(bool isInstalled READ isInstalled NOTIFY infoChanged)
    Q_PROPERTY(QString installedVersion READ installedVersion NOTIFY infoChanged)
    // False also if the source doesn't say.
    Q_PROPERTY(bool isUpdateAvailable READ isUpdateAvailable NOTIFY infoChanged)
    Q_PROPERTY(QString license READ license NOTIFY infoChanged)
    Q_PROPERTY(QString downloadSize READ downloadSize NOTIFY infoChanged)
    // Only an http or https one: it comes from the network, and opens in
    // the browser.
    Q_PROPERTY(QUrl homepage READ homepage NOTIFY infoChanged)
    Q_PROPERTY(QStringList dependencies READ dependencies NOTIFY infoChanged)
    Q_PROPERTY(QString fullDescription READ fullDescription NOTIFY infoChanged)
    // Only Flathub's (https://dl.flathub.org): opening the page downloads
    // them, which tells their server which app is looked at.
    Q_PROPERTY(QList<QUrl> screenshots READ screenshots NOTIFY infoChanged)

    // The queue that installs and uninstalls it: the app's (TaskQueue), set
    // where it's declared.
    Q_PROPERTY(TaskQueue *taskQueue READ taskQueue WRITE setTaskQueue NOTIFY taskQueueChanged)
    // Whether its task, an install or an uninstall, is waiting in taskQueue
    // or running.
    Q_PROPERTY(bool isQueued READ isQueued NOTIFY taskStateChanged)
    // Its task's percent, 0 to 100; -1 while it's unknown (TaskQueue's
    // PercentRole).
    Q_PROPERTY(int taskPercent READ taskPercent NOTIFY taskStateChanged)
    // What its task does (TaskQueue::Action), and whether it runs (TaskQueue's
    // IsRunningRole); Install and false while it has no task in taskQueue.
    Q_PROPERTY(TaskQueue::Action taskAction READ taskAction NOTIFY taskStateChanged)
    Q_PROPERTY(bool isTaskRunning READ isTaskRunning NOTIFY taskStateChanged)
    // Whether its task can be cancelled: it waits in taskQueue, its zum not
    // started (TaskQueue's IsCancellableRole); false while it has no task.
    Q_PROPERTY(bool isTaskCancellable READ isTaskCancellable NOTIFY taskStateChanged)

public:
    using QObject::QObject;
    // Cancels the job if it's still running (its page closed).
    ~PackageDetails() override;

    bool isLoading() const;
    QString errorText() const;
    QString version() const;
    bool isInstalled() const;
    QString installedVersion() const;
    bool isUpdateAvailable() const;
    QString license() const;
    QString downloadSize() const;
    QUrl homepage() const;
    QStringList dependencies() const;
    QString fullDescription() const;
    QList<QUrl> screenshots() const;
    TaskQueue *taskQueue() const;
    void setTaskQueue(TaskQueue *taskQueue);
    bool isQueued() const;
    int taskPercent() const;
    TaskQueue::Action taskAction() const;
    bool isTaskRunning() const;
    bool isTaskCancellable() const;

    // Runs job, which deletes itself, and shows what it finds:
    // componentComplete() does it with the source's on the system.
    void load(InfoJob *job);

    void classBegin() override;
    void componentComplete() override;

Q_SIGNALS:
    void packageChanged();
    void isLoadingChanged();
    void errorTextChanged();
    void infoChanged();
    void taskQueueChanged();
    void taskStateChanged();

private:
    // Puts in m_info what its last task that ended left, if one did: newer
    // than what a job that read the package before it ended found.
    void applyTaskResult();

    QString m_source;
    QString m_packageId;
    QString m_name;
    QString m_description;
    QPointer<InfoJob> m_job;
    QString m_errorText;
    PackageInfo m_info;
    QPointer<TaskQueue> m_taskQueue;
    // Whether its last task that ended since the job started (load()) left
    // it installed; nullopt until one does.
    std::optional<bool> m_isInstalledAfterTask;
};
