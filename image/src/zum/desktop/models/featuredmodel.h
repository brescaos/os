// The featured packages (listfeaturedjob.h) of one source, for the Explore page's
// cards (qml/PackageCard.qml): set its source and its job runs in the
// background, if the source is used. Whether each is queued in the app's
// TaskQueue (taskQueue), its task's action, whether it runs and its
// percent; once the queue installs or uninstalls one, its row says so,
// without asking its source again.
#pragma once

#include "../../lib/jobs/listfeaturedjob.h"
#include "taskqueue.h"

#include <QAbstractListModel>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

class FeaturedModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    // brew or flatpak; set once.
    Q_PROPERTY(QString source READ source WRITE setSource NOTIFY sourceChanged)
    // Whether the source is enabled (zum source enable) and, Homebrew,
    // installed: else nothing runs, and the page hides its cards.
    Q_PROPERTY(bool isSourceUsed READ isSourceUsed NOTIFY sourceChanged)
    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)
    // Why the job failed; empty if it didn't.
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    // The queue that installs and uninstalls them: the app's (TaskQueue), set
    // where it's declared.
    Q_PROPERTY(TaskQueue *taskQueue READ taskQueue WRITE setTaskQueue NOTIFY taskQueueChanged)

public:
    enum Role {
        PackageIdRole = Qt::UserRole + 1,
        NameRole,
        DescriptionRole,
        // A file: URL of its icon; empty where its source has none.
        IconSourceRole,
        IsInstalledRole,
        // Whether the package has a task in taskQueue, waiting or running.
        IsQueuedRole,
        // That task's TaskQueue::Action; Install when the package has no task.
        TaskActionRole,
        // Whether that task runs (TaskQueue's IsRunningRole); false while it
        // waits, and when the package has no task.
        IsTaskRunningRole,
        // That task's percent, 0 to 100 (TaskQueue's PercentRole); -1 until zum
        // says one, and when the package has no task.
        TaskPercentRole,
    };

    using QAbstractListModel::QAbstractListModel;

    QString source() const;
    void setSource(const QString &source);
    bool isSourceUsed() const;
    bool isLoading() const;
    QString errorText() const;
    TaskQueue *taskQueue() const;
    void setTaskQueue(TaskQueue *taskQueue);

    // Runs job, which deletes itself, and shows what it finds: setSource()
    // does it with the source's on the system.
    void load(ListFeaturedJob *job);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void sourceChanged();
    void isLoadingChanged();
    void errorTextChanged();
    void taskQueueChanged();

private:
    // The row of the package; -1 if it isn't one of them.
    int rowOf(const QString &source, const QString &packageId) const;
    // Its installed state, after the queue installed or uninstalled it.
    void setInstalled(const QString &source, const QString &packageId, bool isInstalled);

    QString m_source;
    QPointer<ListFeaturedJob> m_job;
    QList<FeaturedPackage> m_packages;
    QString m_errorText;
    QPointer<TaskQueue> m_taskQueue;
};
