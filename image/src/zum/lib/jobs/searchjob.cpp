#include "searchjob.h"

SearchJob::SearchJob(const QString &term, QObject *parent)
    : Job(parent)
    , m_term(term)
{
}
