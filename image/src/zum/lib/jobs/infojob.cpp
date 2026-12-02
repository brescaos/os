#include "infojob.h"

InfoJob::InfoJob(const SearchResult &package, QObject *parent)
    : Job(parent)
    , m_package(package)
{
}
