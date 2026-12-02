#include "infojob.h"

InfoJob::InfoJob(const Package &package, QObject *parent)
    : Job(parent)
    , m_package(package)
{
}
