#include "lock.h"

#include "../output/progress.h"
#include "error.h"

#include <KLocalizedString>

#include <QFile>

#include <cerrno>
#include <cstdio>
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
    if (flock(lock, LOCK_EX | LOCK_NB) == 0) {
        return;
    }
    if (errno == EWOULDBLOCK) {
        // Another zum has it (zum update from its timer, an install): its
        // turn first.
        const QString waitingMessage = i18n("Waiting for another zum to finish…");
        std::fprintf(stderr, "%s\n", qPrintable(waitingMessage));
        // In zum's log too: zum-desktop shows no stderr.
        writeToJournal(waitingMessage);
        // A signal's handler may interrupt the wait: wait again.
        int waitResult = 0;
        do {
            waitResult = flock(lock, LOCK_EX);
        } while (waitResult == -1 && errno == EINTR);
        if (waitResult == 0) {
            return;
        }
    }
    throw ZumError{i18n("%1 can't be locked: %2", lockPath, QString::fromLocal8Bit(std::strerror(errno)))};
}
