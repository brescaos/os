// Removing Homebrew, step by step, on a folder of the test's with fakes of
// every program (tests/fakes/): what runs, in which order, as which user,
// what's left of someone else's, and nothing touched when it isn't zum's.
#include "fakesystemtest.h"

#include "../../../../../lib/sources/brew/jobs/uninstalljob.h"

#include <QTimer>

using namespace Qt::StringLiterals;

class UninstallJobTest : public FakeSystemTest
{
    Q_OBJECT

public:
    UninstallJobTest()
        : FakeSystemTest(u"zum-brew-uninstall"_s)
    {
    }

private:
    std::unique_ptr<Brew::UninstallJob> runJob(const std::function<void(Brew::UninstallJob *)> &whileRunning = {})
    {
        return FakeSystemTest::runJob<Brew::UninstallJob>(whileRunning);
    }

    // Homebrew as InstallJob leaves it: linuxbrew, its home with Homebrew and
    // its cache, and brew enabled.
    void install()
    {
        addAccount();
        QVERIFY(QDir().mkpath(m_paths.prefix() + u"/bin"_s));
        QVERIFY(QDir().mkpath(m_paths.home() + u"/.cache/Homebrew"_s));
        writeFile(m_paths.brew());
        writeFile(m_paths.prefix() + u"/bin/wget"_s);
        QVERIFY(QFile::link(m_paths.shim, m_paths.link()));
    }

    QStringList checkingCalls() const
    {
        return {call(u"getent"_s, {u"passwd"_s, u"linuxbrew"_s}), call(u"getent"_s, {u"group"_s, u"wheel"_s}),
                call(u"pgrep"_s, {u"-u"_s, u"linuxbrew"_s})};
    }

    QStringList removingCalls() const
    {
        const QStringList findArguments{m_paths.home(), u"-mindepth"_s, u"1"_s, u"-xdev"_s, u"-delete"_s};
        return {sandboxed(1, m_paths.find, findArguments), call(u"find"_s, findArguments),
                call(u"systemctl"_s, {u"stop"_s, u"var-opt-linuxbrew.mount"_s}), call(u"userdel"_s, {u"linuxbrew"_s})};
    }

    // Nothing changed: Homebrew as install() left it.
    void verifyNothingChanged()
    {
        QVERIFY(QFile::exists(m_paths.brew()));
        QVERIFY(QFileInfo(m_paths.link()).isSymLink());
        QVERIFY(QFile(fake(u"passwd"_s)).size() > 0);
        for (const QString &call : calls()) {
            QVERIFY2(call.startsWith(u"getent"_s) || call.startsWith(u"pgrep"_s), qPrintable(call));
        }
    }

private Q_SLOTS:
    void init()
    {
        setUpFakeSystem();
    }

    void testRemovesEverything()
    {
        install();

        const auto job = runJob();
        QCOMPARE(job->errorText(), QString());
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), checkingCalls() + removingCalls());
        QCOMPARE(m_steps,
                 (QStringList{
                     u"✓ brew disabled"_s,
                     u"✓ Homebrew removed"_s,
                     u"✓ Folder unmounted: "_s + m_paths.home(),
                     u"✓ Folder removed: "_s + m_paths.home(),
                     u"✓ User removed: linuxbrew"_s,
                 }));
        QVERIFY(!QFileInfo(m_paths.link()).isSymLink());
        QVERIFY(!QFileInfo::exists(m_paths.home()));
        QCOMPARE(QFile(fake(u"passwd"_s)).size(), 0);
        QVERIFY(m_warnings.isEmpty());
    }

    void testSaysWhenTheresNothingToRemove()
    {
        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), QStringList{call(u"getent"_s, {u"passwd"_s, u"linuxbrew"_s})});
        QCOMPARE(m_steps, QStringList{u"✓ Homebrew isn't installed"_s});
    }

    void testRemovesWhatsLeftOfAnUnfinishedInstallation_data()
    {
        QTest::addColumn<bool>("hasLink");
        QTest::addColumn<bool>("hasHome");
        QTest::addColumn<QStringList>("steps");
        QTest::newRow("only the link") << true << false << QStringList{u"✓ brew disabled"_s};
        QTest::newRow("the account, without its home") << false << false << QStringList{u"✓ User removed: linuxbrew"_s};
        QTest::newRow("the account and its home, not enabled")
            << false << true
            << QStringList{u"✓ Homebrew removed"_s, u"✓ Folder unmounted: @HOME@"_s, u"✓ Folder removed: @HOME@"_s,
                           u"✓ User removed: linuxbrew"_s};
    }

    void testRemovesWhatsLeftOfAnUnfinishedInstallation()
    {
        QFETCH(bool, hasLink);
        QFETCH(bool, hasHome);
        QFETCH(QStringList, steps);
        if (hasLink) {
            QVERIFY(QFile::link(m_paths.shim, m_paths.link()));
        } else {
            addAccount();
        }
        if (hasHome) {
            QVERIFY(QDir().mkpath(m_paths.home() + u"/brew/Library"_s));
        }

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(m_steps, steps.replaceInStrings(u"@HOME@"_s, m_paths.home()));
        QVERIFY(!QFileInfo(m_paths.link()).isSymLink());
        QVERIFY(!QFileInfo::exists(m_paths.home()));
        QCOMPARE(QFile(fake(u"passwd"_s)).size(), 0);
    }

    void testLeavesABrewThatIsntZums()
    {
        install();
        QVERIFY(QFile::remove(m_paths.link()));
        writeFile(m_paths.link(), "#!/bin/sh\n");

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(m_warnings, QStringList{m_paths.link() + u" isn't zum's: it stays."_s});
        QVERIFY(QFileInfo(m_paths.link()).isFile());
        QVERIFY(!QFileInfo::exists(m_paths.home()));
    }

    void testTouchesNothingThatIsntZums_data()
    {
        QTest::addColumn<QString>("change");
        QTest::addColumn<QString>("error");
        QTest::newRow("a linuxbrew that can log in")
            << u"login shell"_s << u"the user linuxbrew already exists, and can log in: zum doesn't take it over."_s;
        QTest::newRow("a linuxbrew in wheel")
            << u"wheel"_s << u"the user linuxbrew already exists, and is an administrator (group wheel): zum doesn't take it over."_s;
        QTest::newRow("a home others can write to")
            << u"home"_s << u"@HOME@ is already there, and isn't the folder of the user linuxbrew: zum doesn't take it over."_s;
        QTest::newRow("a home without linuxbrew") << u"no account"_s << u"@HOME@ is there, but the user linuxbrew isn't: zum doesn't remove it."_s;
        QTest::newRow("linuxbrew running something")
            << u"running"_s << u"the user linuxbrew is running something, maybe brew: try again when it finishes."_s;
    }

    void testTouchesNothingThatIsntZums()
    {
        QFETCH(QString, change);
        QFETCH(QString, error);
        install();
        if (change == u"login shell"_s || change == u"no account"_s) {
            QVERIFY(QFile::remove(fake(u"passwd"_s)));
            if (change == u"login shell"_s) {
                writeFile(fake(u"passwd"_s), u"linuxbrew:x:%1:%2::%3:/bin/bash\n"_s.arg(getuid()).arg(getgid()).arg(m_paths.home()).toUtf8());
            } else {
                writeFile(fake(u"passwd"_s));
            }
        } else if (change == u"wheel"_s) {
            writeFile(fake(u"group"_s), "wheel:x:10:admin,linuxbrew\n");
        } else if (change == u"home"_s) {
            QVERIFY(chmod(QFile::encodeName(m_paths.home()).constData(), 0757) == 0);
        } else if (change == u"running"_s) {
            writeFile(fake(u"running"_s));
        }

        const auto job = runJob();
        QCOMPARE(job->errorText(), error.replace(u"@HOME@"_s, m_paths.home()));
        QVERIFY(m_steps.isEmpty());
        QVERIFY(QFile::exists(m_paths.brew()));
        QVERIFY(QFileInfo(m_paths.link()).isSymLink());
        for (const QString &call : calls()) {
            QVERIFY2(call.startsWith(u"getent"_s) || call.startsWith(u"pgrep"_s), qPrintable(call));
        }
    }

    void testRefusesAFolderSomeoneElseCouldChange()
    {
        install();
        QVERIFY(chmod(QFile::encodeName(m_paths.binFolder).constData(), 0757) == 0);

        const auto job = runJob();
        QCOMPARE(job->errorText(), m_paths.binFolder + u" must be a folder of root's that only root can write to."_s);
        QCOMPARE(calls(), QStringList());
        verifyNothingChanged();
    }

    void testStopsWhenAStepFails_data()
    {
        QTest::addColumn<QString>("failing");
        QTest::addColumn<QString>("error");
        QTest::newRow("removing Homebrew") << u"find"_s << u"Homebrew couldn't be removed from @HOME@."_s;
        QTest::newRow("unmounting") << u"systemctl-stop"_s << u"the folder @HOME@ couldn't be unmounted."_s;
        QTest::newRow("removing the user") << u"userdel"_s << u"the user linuxbrew couldn't be removed."_s;
    }

    void testStopsWhenAStepFails()
    {
        QFETCH(QString, failing);
        QFETCH(QString, error);
        install();
        writeFile(fake(u"fail-"_s + failing));

        const auto job = runJob();
        QCOMPARE(job->errorText(), error.replace(u"@HOME@"_s, m_paths.home()));
        QVERIFY(QFile(fake(u"passwd"_s)).size() > 0);
        // Running it again goes on from there.
        QVERIFY(QFile::remove(fake(u"fail-"_s + failing)));
        m_steps.clear();
        QCOMPARE(runJob()->error(), 0);
        QVERIFY(!QFileInfo::exists(m_paths.home()));
        QCOMPARE(QFile(fake(u"passwd"_s)).size(), 0);
    }

    void testCancellingStopsTheStep()
    {
        install();
        writeFile(fake(u"slow-find"_s), "30");

        const auto job = runJob([](Brew::UninstallJob *job) {
            connect(job, &Brew::Job::stepStarted, job, [job](const QString &text) {
                if (text == u"Removing Homebrew..."_s) {
                    // Once the fake systemd-run has written its pid.
                    QTimer::singleShot(500, job, &Brew::Job::cancel);
                }
            });
        });
        QCOMPARE(job->error(), int(KJob::KilledJobError));
        const QString unit = u"zum-brew-uninstall-%1-1"_s.arg(QCoreApplication::applicationPid());
        QVERIFY(calls().contains(call(u"systemctl"_s, {u"stop"_s, unit})));
        // linuxbrew stays, for running it again.
        QVERIFY(QFile(fake(u"passwd"_s)).size() > 0);
    }
};

QTEST_GUILESS_MAIN(UninstallJobTest)
#include "uninstalljobtest.moc"
