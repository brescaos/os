// How a job shows when it isn't on a terminal, and its log: what the
// commands printed, cleaned.
#include "../../../cli/output/progress.h"
#include "../../../lib/core/job.h"

#include <QFile>
#include <QTest>

#include <cstdio>

using namespace Qt::StringLiterals;

namespace
{

// A job the test drives: it emits what it's told.
class TestJob : public Job
{
public:
    TestJob()
        : Job(nullptr)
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
    }

    void testShowsOnlyTheFinishedStepsOutsideATerminal()
    {
        std::FILE *screen = std::tmpfile();
        Progress progress(screen, [](const QString &) {});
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

    void testLogsWhatTheCommandsPrintCleaned()
    {
        std::FILE *screen = std::tmpfile();
        QStringList loggedLines;
        Progress progress(screen, [&loggedLines](const QString &line) {
            loggedLines << line;
        });
        TestJob job;
        progress.follow(job);
        Q_EMIT job.output(u"==> \x1b[1mDownloading\x1b[0m\r100%"_s);
        std::fclose(screen);

        QCOMPARE(loggedLines, QStringList{u"100%"_s});
    }

    void testShowsTheStepsOfJobsAtOnceAsTheyFinish()
    {
        std::FILE *screen = std::tmpfile();
        Progress progress(screen, [](const QString &) {});
        TestJob brew;
        TestJob flatpak;
        progress.follow(brew, u"brew"_s);
        progress.follow(flatpak, u"flatpak"_s);
        Q_EMIT brew.stepStarted(u"Updating Homebrew's catalog..."_s);
        Q_EMIT flatpak.stepStarted(u"Updating Flatpak's catalog..."_s);
        Q_EMIT flatpak.stepFinished(u"Flatpak's catalog updated"_s, true);
        Q_EMIT brew.stepFinished(u"Homebrew's catalog updated"_s, true);

        const QString shown = readScreen(screen);
        std::fclose(screen);
        QVERIFY2(QRegularExpression(u"^  . Flatpak's catalog updated \\(0:00\\)\n  . Homebrew's catalog updated \\(0:00\\)\n$"_s)
                     .match(shown)
                     .hasMatch(),
                 qPrintable(shown));
    }

    void testHidesTheFinishedStepsIfAsked()
    {
        std::FILE *screen = std::tmpfile();
        Progress progress(screen, [](const QString &) {}, Progress::FinishedSteps::Hidden);
        TestJob job;
        progress.follow(job);
        Q_EMIT job.stepStarted(u"Searching Flatpak..."_s);
        Q_EMIT job.stepFinished(u"Flatpak searched"_s, true);

        const QString shown = readScreen(screen);
        std::fclose(screen);
        QCOMPARE(shown, QString());
    }

    void testLogsTheLinesOfJobsAtOnceAfterTheirNames()
    {
        std::FILE *screen = std::tmpfile();
        QStringList loggedLines;
        Progress progress(screen, [&loggedLines](const QString &line) {
            loggedLines << line;
        });
        TestJob brew;
        TestJob flatpak;
        progress.follow(brew, u"brew"_s);
        progress.follow(flatpak, u"flatpak"_s);
        Q_EMIT brew.output(u"==> Updating Homebrew..."_s);
        Q_EMIT flatpak.output(u"Updating appstream data for remote flathub"_s);
        std::fclose(screen);

        QCOMPARE(loggedLines, (QStringList{u"brew: ==> Updating Homebrew..."_s, u"flatpak: Updating appstream data for remote flathub"_s}));
    }
};

QTEST_GUILESS_MAIN(ProgressTest)
#include "progresstest.moc"
