// How a job shows when it isn't on a terminal, and its log: what the
// commands printed, as they printed it, only the administrator's.
#include "../../cli/progress.h"
#include "../../lib/sources/brew/jobs/job.h"

#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

#include <cstdio>
#include <sys/stat.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{

// A job the test drives: it emits what it's told.
class TestJob : public Brew::Job
{
public:
    TestJob()
        : Brew::Job({}, u"zum-test"_s, nullptr)
    {
    }

    void start() override
    {
    }
};

}

class ProgressTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_logFolder;

    // What progress wrote to screen.
    static QString readScreen(std::FILE *screen)
    {
        std::fflush(screen);
        std::rewind(screen);
        QFile file;
        if (!file.open(screen, QIODevice::ReadOnly)) {
            return {};
        }
        return QString::fromUtf8(file.readAll());
    }

private Q_SLOTS:
    void init()
    {
        qputenv("LANGUAGE", "en");
        qunsetenv("SUDO_UID");
        qunsetenv("SUDO_GID");
    }

    void testShowsOnlyTheFinishedStepsOutsideATerminal()
    {
        std::FILE *screen = std::tmpfile();
        Progress progress(u"test"_s, screen, m_logFolder.path());
        TestJob job;
        progress.follow(job);
        Q_EMIT job.stepStarted(u"Installing Homebrew..."_s);
        Q_EMIT job.output(u"==> \x1b[1mDownloading\x1b[0m"_s);
        Q_EMIT job.stepFinished(u"Homebrew installed"_s, true);
        Q_EMIT job.stepFinished(u"Homebrew is already installed"_s, true);
        Q_EMIT job.stepStarted(u"Enabling brew..."_s);
        Q_EMIT job.stepFinished(u"Enabling brew..."_s, false);

        const QString shown = readScreen(screen);
        std::fclose(screen);
        // No spinner nor colors; the time of what took some.
        QVERIFY2(QRegularExpression(u"^  . Homebrew installed \\(0:00\\)\n"_s).match(shown).hasMatch(), qPrintable(shown));
        QVERIFY(shown.contains(u"Homebrew is already installed\n"_s));
        QVERIFY(shown.endsWith(u" Enabling brew...\n"_s));
        QVERIFY(!shown.contains(u'\x1b'));
        QVERIFY(!shown.contains(u"Downloading"_s));
    }

    void testLogsWhatTheCommandsPrintAsTheyPrintIt()
    {
        std::FILE *screen = std::tmpfile();
        Progress progress(u"test"_s, screen, m_logFolder.path());
        TestJob job;
        progress.follow(job);
        const QString line = u"==> \x1b[1mDownloading\x1b[0m\r100%"_s;
        Q_EMIT job.output(line);
        std::fclose(screen);

        QFile log(progress.logPath());
        QVERIFY(log.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(log.readAll()), line + u'\n');
        QVERIFY(QFileInfo(progress.logPath()).fileName().startsWith(u"zum-test-"_s));
        QVERIFY(progress.logPath().endsWith(u".log"_s));
        QCOMPARE(QFileInfo(progress.logPath()).permissions(), QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser);
    }

    void testGivesTheLogToWhoeverRanSudo()
    {
        // As a non-root, the test can only give it to itself: that it's
        // given to another uid shows on the VM (sudo zum source install brew).
        qputenv("SUDO_UID", QByteArray::number(getuid()));
        qputenv("SUDO_GID", QByteArray::number(getgid()));
        std::FILE *screen = std::tmpfile();
        Progress progress(u"test"_s, screen, m_logFolder.path());
        std::fclose(screen);
        struct stat status;
        QVERIFY(stat(QFile::encodeName(progress.logPath()).constData(), &status) == 0);
        QCOMPARE(status.st_uid, getuid());
        QCOMPARE(status.st_gid, getgid());
        QCOMPARE(status.st_mode & 0777, mode_t(0600));
    }
};

QTEST_GUILESS_MAIN(ProgressTest)
#include "progresstest.moc"
