// What's installed from every used source (listinstalledjob.h), for the Installed
// page (qml/InstalledPage.qml): one list, by name, whatever the source, of
// those whose name or id has filterText and of the kind asked for. Each
// source's job runs in the background once it's declared. Whether each is
// queued in the app's TaskQueue to be uninstalled, and its percent; one
// uninstalled leaves the list.
#pragma once

#include "../../lib/jobs/listinstalledjob.h"
#include "taskqueue.h"

#include <QAbstractListModel>
#include <QPointer>
#include <QQmlParserStatus>
#include <QtQml/qqmlregistration.h>

class InstalledModel : public QAbstractListModel, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    QML_ELEMENT
    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)
    // Why each source that failed did; the others' packages still show.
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
        // Its icon's name in the icon theme (Source::themeIconName());
        // empty where its source has none.
        IconSourceRole,
        // Whether its task (an uninstall) is waiting in taskQueue or running.
        IsQueuedRole,
        // Its task's percent, 0 to 100; -1 while it's unknown or it has none
        // (TaskQueue's PercentRole).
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

    // Runs jobs, which delete themselves, and shows what each finds as it
    // finishes: componentComplete() does it with the used sources'.
    void load(const QList<ListInstalledJob *> &jobs);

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

private:
    // The row of the package; -1 if it isn't shown.
    int rowOf(const QString &source, const QString &packageId) const;

    // Fills the rows again from every package found, after one of them changed.
    void updateRows();

    int m_runningJobs = 0;
    QStringList m_errorTexts;
    QString m_filterText;
    Kind m_kind = AllKinds;
    QPointer<TaskQueue> m_taskQueue;
    // Every package found, by name.
    QList<Package> m_packages;
    // Those shown.
    QList<Package> m_rows;
};
