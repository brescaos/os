#include "installtasksmodel.h"

#include "taskqueue.h"

bool InstallTasksModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex task = sourceModel()->index(sourceRow, 0, sourceParent);
    return task.data(TaskQueue::ActionRole).toInt() == TaskQueue::Install;
}
