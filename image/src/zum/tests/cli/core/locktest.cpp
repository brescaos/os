// One zum at a time: the lock it takes before changing or updating a source.
#include "../../../cli/core/error.h"
#include "../../../cli/core/lock.h"

#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class LockTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testOnlyOneZumHoldsTheLock()
    {
        QTemporaryDir folder;
        const QString lockPath = folder.filePath(u"zum.lock"_s);
        acquireLock(lockPath);
        QCOMPARE(QFileInfo(lockPath).permissions(), QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser);

        // Another open file, as another zum's: flock() refuses it too.
        try {
            acquireLock(lockPath);
            QFAIL("the lock was taken twice");
        } catch (const ZumError &error) {
            QCOMPARE(error.message, u"zum is already running: try again when it finishes."_s);
            QCOMPARE(error.exitStatus, 1);
        }
    }

    void testFailsWhereItCantBeOpened()
    {
        QVERIFY_THROWS_EXCEPTION(ZumError, acquireLock(u"/nonexistent/zum.lock"_s));
    }
};

QTEST_GUILESS_MAIN(LockTest)
#include "locktest.moc"
