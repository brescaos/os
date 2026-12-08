// One zum at a time: the lock it takes before changing or updating a source.
#include "../../../cli/core/error.h"
#include "../../../cli/core/lock.h"

#include <QFile>
#include <QFileInfo>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QTest>

#include <atomic>
#include <csignal>
#include <cstdio>
#include <fcntl.h>
#include <pthread.h>
#include <sys/file.h>
#include <thread>
#include <unistd.h>

using namespace Qt::StringLiterals;

class LockTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testTakesTheLock()
    {
        QTemporaryDir folder;
        const QString lockPath = folder.filePath(u"zum.lock"_s);
        acquireLock(lockPath);
        QCOMPARE(QFileInfo(lockPath).permissions(), QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser);
    }

    // Another open file, as another zum's: it says so on stderr, keeps waiting
    // through a signal's handler, and takes it once that one lets go.
    void testWaitsForAnotherZum()
    {
        QTemporaryDir folder;
        const QString lockPath = folder.filePath(u"zum.lock"_s);
        const int otherZumsLock = open(QFile::encodeName(lockPath).constData(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
        QVERIFY(otherZumsLock != -1);
        QCOMPARE(flock(otherZumsLock, LOCK_EX), 0);
        // stderr into a file while it waits.
        const QString stderrPath = folder.filePath(u"stderr"_s);
        const int stderrFile = open(QFile::encodeName(stderrPath).constData(), O_WRONLY | O_CREAT | O_CLOEXEC, 0600);
        QVERIFY(stderrFile != -1);
        std::fflush(stderr);
        const int savedStderr = dup(STDERR_FILENO);
        QVERIFY(savedStderr != -1);
        QVERIFY(dup2(stderrFile, STDERR_FILENO) != -1);
        close(stderrFile);

        // A handler without SA_RESTART: a blocked flock() returns EINTR.
        struct sigaction doingNothing = {};
        doingNothing.sa_handler = [](int) {};
        sigemptyset(&doingNothing.sa_mask);
        struct sigaction previousAction = {};
        QCOMPARE(sigaction(SIGUSR1, &doingNothing, &previousAction), 0);

        std::atomic<bool> hasLock = false;
        std::atomic<bool> hasFailed = false;
        std::thread waiting([&] {
            try {
                acquireLock(lockPath);
                hasLock = true;
            } catch (const ZumError &) {
                hasFailed = true;
            }
        });
        // Whatever the test finds: the other zum lets go, the thread ends
        // and stderr comes back.
        const auto restore = qScopeGuard([&] {
            close(otherZumsLock);
            waiting.join();
            std::fflush(stderr);
            dup2(savedStderr, STDERR_FILENO);
            close(savedStderr);
            sigaction(SIGUSR1, &previousAction, nullptr);
        });
        // Once it says so, it waits; a signal doesn't end that.
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo(stderrPath).size() > 0, 5000);
        QTest::qWait(100);
        QCOMPARE(pthread_kill(waiting.native_handle(), SIGUSR1), 0);
        QTest::qWait(100);
        QVERIFY(!hasLock);
        QVERIFY(!hasFailed);

        QCOMPARE(flock(otherZumsLock, LOCK_UN), 0);
        QTRY_VERIFY_WITH_TIMEOUT(hasLock, 5000);
        QVERIFY(!hasFailed);
        QFile said(stderrPath);
        QVERIFY(said.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(said.readAll()), u"Waiting for another zum to finish…\n"_s);
    }

    void testFailsWhereItCantBeOpened()
    {
        QVERIFY_THROWS_EXCEPTION(ZumError, acquireLock(u"/nonexistent/zum.lock"_s));
    }
};

QTEST_GUILESS_MAIN(LockTest)
#include "locktest.moc"
