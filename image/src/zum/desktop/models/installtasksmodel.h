// The installs of the app's task queue (TaskQueue, its sourceModel),
// without its uninstalls, in the queue's order: the one running first, if
// it's an install, then those waiting. The Installed page's list of them
// (InstalledPage.qml).
#pragma once

#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

class InstallTasksModel : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT

public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
};
