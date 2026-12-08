#include "listfeaturedjob.h"

ListFeaturedJob::ListFeaturedJob(const QStringList &ids, QObject *parent)
    : Job(parent)
    , m_ids(ids)
{
}
