// What's installed from every used source (listinstalledjob.h), for the Installed
// page (qml/InstalledPage.qml): one list, by name, whatever the source, of
// those whose name or id has filterText and of the kind asked for. Each
// source's job runs in the background once it's declared. Whether each is
// queued in the app's TaskQueue to be uninstalled, and its percent; one
// uninstalled leaves the list, and once the queue installs one its source
// is listed again, which shows it.
#pragma once

#include "../../lib/jobs/listinstalledjob.h"
#include "taskqueue.h"

#include <QAbstractListModel>
#include <QHash>
#include <QMap>
#include <QPointer>
#include <QQmlParserStatus>
#include <QtQml/qqmlregistration.h>

class Source;

class InstalledModel : public QAbstractListModel, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    QML_ELEMENT
    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)
    // Why each source that failed did, in the order of their ids; the
    // others' packages still show.
    Q_PROPERTY(QStringList errorTexts READ errorTexts NOTIFY errorTextsChanged)
    // Shown only those whose name or id has it, without case; all if empty.
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(Kind kind READ kind WRITE setKind NOTIFY kindChanged)
    // The queue that uninstalls them: the app's (TaskQueue), set where it's
    // declared.
    Q_PROPERTY(TaskQueue *taskQueue READ taskQueue WRITE setTaskQueue NOTIFY taskQueueChanged)

public:
    // Which packages show, by their source's kind (Source::Kind).
    enum Kind {
        AllKinds,
        Apps,
        Tools,
    };
    Q_ENUM(Kind)

    enum Role {
        SourceRole = Qt::UserRole + 1,
        PackageIdRole,
        NameRole,
        VersionRole,
        DescriptionRole,
        // Its icon: an image's URL or a name in the icon theme
        // (Source::iconSource()); empty where its source has none.
        IconSourceRole,
        // Whether the package has a task in taskQueue, waiting or running
        // (today only an uninstall).
        IsQueuedRole,
        // Whether that task runs (TaskQueue's IsRunningRole); false while it
        // waits, and when the package has no task.
        IsTaskRunningRole,
        // Whether that task can be cancelled (TaskQueue's
        // IsCancellableRole); false when the package has no task.
        IsTaskCancellableRole,
        // That task's percent, 0 to 100 (TaskQueue's PercentRole); -1 until
        // zum says one, and when the package has no task.
        TaskPercentRole,
    };

    using QAbstractListModel::QAbstractListModel;

    bool isLoading() const;
    QStringList errorTexts() const;
    QString filterText() const;
    void setFilterText(const QString &filterText);
    Kind kind() const;
    void setKind(Kind kind);
    TaskQueue *taskQueue() const;
    void setTaskQueue(TaskQueue *taskQueue);

    // Runs job, which deletes itself, to list what the source sourceId has
    // installed: once it finishes, what it found replaces that source's
    // packages, or, if it failed, its error shows and they stay. Only each
    // source's last job counts: one that another replaced changes nothing
    // when it ends. componentComplete() runs one for each used source.
    void load(const QString &sourceId, ListInstalledJob *job);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void classBegin() override;
    void componentComplete() override;

Q_SIGNALS:
    void isLoadingChanged();
    void errorTextsChanged();
    void filterTextChanged();
    void kindChanged();
    void taskQueueChanged();

protected:
    // A new job, which deletes itself, that lists what source has
    // installed: its own; a test's fake instead.
    virtual ListInstalledJob *createListInstalledJob(const Source &source);

private:
    // The row of the package; -1 if it isn't shown.
    int rowOf(const QString &source, const QString &packageId) const;

    // Fills the rows again from every package found, after one of them changed.
    void updateRows();

    // Each source's last job, while it runs, by source id.
    QHash<QString, ListInstalledJob *> m_jobs;
    // Why each source's last job that ended failed, by source id.
    QMap<QString, QString> m_errorTexts;
    QString m_filterText;
    Kind m_kind = AllKinds;
    QPointer<TaskQueue> m_taskQueue;
    // Every package found, by name.
    QList<Package> m_packages;
    // Those shown.
    QList<Package> m_rows;
};
