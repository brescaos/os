#include "listfeaturedjob.h"

#include <QSettings>

using namespace Qt::StringLiterals;

QStringList Featured::ids(const QString &source, const QString &path)
{
    const QSettings settings(path, QSettings::IniFormat);
    return settings.value(u"Featured/"_s + source).toStringList();
}

ListFeaturedJob::ListFeaturedJob(const QStringList &ids, QObject *parent)
    : Job(parent)
    , m_ids(ids)
{
}
