#include "lock.h"

#include "error.h"

#include <KLocalizedString>

#include <QFile>

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/file.h>

void acquireLock(const QString &lockPath)
{
    // Root's, 0600, in a folder only root writes to; never closed: the lock
    // goes when zum does.
    const int lock = open(QFile::encodeName(lockPath).constData(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (lock == -1) {
        throw ZumError{i18n("%1 can't be opened: %2", lockPath, QString::fromLocal8Bit(std::strerror(errno)))};
    }
    if (flock(lock, LOCK_EX | LOCK_NB) != 0) {
        throw ZumError{i18n("zum is already running: try again when it finishes.")};
    }
}
