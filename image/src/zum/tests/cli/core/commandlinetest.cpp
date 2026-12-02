// One zum at a time: the lock it takes before changing or updating a source.
#include "../../../cli/core/commandline.h"

#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

#include <sys/wait.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

class CommandLineTest : public QObject
{
    Q_OBJECT

private:
    // The exit status of a zum that tries to take lockPath, in a process of
    // its own: lockOrExit() exits when it can't.
    static int lockInAnotherProcess(const QString &lockPath)
    {
        const pid_t child = fork();
        if (child == 0) {
            lockOrExit(lockPath);
            _exit(0);
        }
        int status = 0;
        waitpid(child, &status, 0);
        return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    }

private Q_SLOTS:
    void testOnlyOneZumHoldsTheLock()
    {
        QTemporaryDir folder;
        const QString lockPath = folder.filePath(u"zum.lock"_s);
        QCOMPARE(lockInAnotherProcess(lockPath), 0);
        QCOMPARE(QFileInfo(lockPath).permissions(), QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser);

        lockOrExit(lockPath);
        QCOMPARE(lockInAnotherProcess(lockPath), 1);
    }
};

QTEST_GUILESS_MAIN(CommandLineTest)
#include "commandlinetest.moc"
