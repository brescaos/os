// Updating Homebrew's catalog: the checks installing makes, then brew update
// as linuxbrew, sandboxed.
#include "fakesystemtest.h"

#include "../../../../../lib/sources/brew/jobs/updatejob.h"

#include <QTimer>

using namespace Qt::StringLiterals;

class UpdateJobTest : public FakeSystemTest
{
    Q_OBJECT

public:
    UpdateJobTest()
        : FakeSystemTest(u"zum-brew-update"_s)
    {
    }

private:
    // How root makes sure home is mounted with nosuid.
    QStringList protectingCalls() const
    {
        return {call(u"systemctl"_s, {u"start"_s, u"var-opt-linuxbrew.mount"_s}),
                call(u"findmnt"_s, {u"--noheadings"_s, u"--output"_s, u"OPTIONS"_s, u"--mountpoint"_s, m_paths.home()})};
    }

    std::unique_ptr<Brew::UpdateJob> runJob(const std::function<void(Brew::UpdateJob *)> &whileRunning = {})
    {
        return FakeSystemTest::runJob<Brew::UpdateJob>(whileRunning);
    }

private Q_SLOTS:
    void init()
    {
        setUpFakeSystem();
        // linuxbrew, its home and the fake brew, as installing leaves them.
        addAccount();
        QVERIFY(QDir().mkpath(m_paths.prefix() + u"/bin"_s));
        QFile brew(fake(u"brew"_s));
        QVERIFY(brew.open(QIODevice::ReadOnly));
        writeFile(m_paths.brew(), brew.readAll().replace("@FAKES@", m_fakes.toUtf8()));
        QVERIFY(QFile::setPermissions(m_paths.brew(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    }

    void testUpdatesTheCatalogAsLinuxbrew()
    {
        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(),
                 QStringList({call(u"getent"_s, {u"passwd"_s, u"linuxbrew"_s}), call(u"getent"_s, {u"group"_s, u"wheel"_s})})
                     + protectingCalls()
                     + QStringList({sandboxed(1, m_paths.brew(), {u"update"_s}), call(u"brew"_s, {u"update"_s}),
                                    sandboxed(2, m_paths.brew(), {u"search"_s, u"--formula"_s, u"git"_s}, {u"HOMEBREW_NO_AUTO_UPDATE=1"_s}),
                                    call(u"brew"_s, {u"search"_s, u"--formula"_s, u"git"_s})}));
        QCOMPARE(m_steps, (QStringList{u"✓ Folder mounted: "_s + m_paths.home(), u"✓ Homebrew's catalog updated"_s}));
        // What getent and findmnt print is only zum's to read: not in the log.
        QCOMPARE(m_output, QStringList{});
    }

    void testFailsWithoutHomebrew_data()
    {
        QTest::addColumn<bool>("hasAccount");
        QTest::newRow("no linuxbrew") << false;
        QTest::newRow("linuxbrew, but no brew") << true;
    }

    void testFailsWithoutHomebrew()
    {
        QFETCH(bool, hasAccount);
        QVERIFY(QFile::remove(m_paths.brew()));
        if (!hasAccount) {
            QVERIFY(QFile::remove(fake(u"passwd"_s)));
            writeFile(fake(u"passwd"_s));
        }

        const auto job = runJob();
        QCOMPARE(job->errorText(), u"Homebrew isn't installed. An administrator can install it with: sudo zum source install brew"_s);
        for (const QString &call : calls()) {
            QVERIFY2(!call.startsWith(u"systemd-run"_s), qPrintable(call));
        }
    }

    void testRefusesAHomeThatIsntLinuxbrews()
    {
        QVERIFY(chmod(QFile::encodeName(m_paths.home()).constData(), 0757) == 0);

        const auto job = runJob();
        QCOMPARE(job->errorText(), m_paths.home() + u" is already there, and isn't the folder of the user linuxbrew: zum doesn't take it over."_s);
        for (const QString &call : calls()) {
            QVERIFY2(call.startsWith(u"getent"_s), qPrintable(call));
        }
    }

    void testRunsNothingOfHomebrewWithoutNosuid()
    {
        QVERIFY(QFile::remove(fake(u"mount-options"_s)));
        writeFile(fake(u"mount-options"_s), "rw,nodev,relatime\n");

        const auto job = runJob();
        QCOMPARE(job->errorText(), m_paths.home() + u" isn't mounted without setuid: zum doesn't run Homebrew in it."_s);
        for (const QString &call : calls()) {
            QVERIFY2(!call.startsWith(u"systemd-run"_s), qPrintable(call));
        }
    }

    void testFailsWhenBrewDoes()
    {
        writeFile(fake(u"fail-brew-update"_s));

        const auto job = runJob();
        QCOMPARE(job->errorText(), u"Homebrew's catalog couldn't be updated."_s);
        QCOMPARE(m_steps.last(), u"✗ Updating Homebrew's catalog (brew update)..."_s);
        QCOMPARE(m_output.last(), u"Warning: what brew update found"_s);
    }

    void testFailsWhenLoadingTheCatalogDoes()
    {
        writeFile(fake(u"fail-brew-search"_s));

        const auto job = runJob();
        QCOMPARE(job->errorText(), u"Homebrew's catalog couldn't be updated."_s);
        QCOMPARE(m_steps.last(), u"✗ Updating Homebrew's catalog (brew update)..."_s);
        QCOMPARE(m_output.last(), u"Warning: what brew search found"_s);
    }

    void testCancellingStopsBrew()
    {
        writeFile(fake(u"slow-brew-update"_s), "30");

        const auto job = runJob([](Brew::UpdateJob *job) {
            connect(job, &Brew::UpdateJob::stepStarted, job, [job](const QString &text) {
                if (text == u"Updating Homebrew's catalog (brew update)..."_s) {
                    // Once the fake systemd-run has written its pid.
                    QTimer::singleShot(500, job, &Brew::UpdateJob::cancel);
                }
            });
        });
        QCOMPARE(job->error(), int(KJob::KilledJobError));
        const QString unit = u"zum-brew-update-%1-1"_s.arg(QCoreApplication::applicationPid());
        QVERIFY(calls().contains(call(u"systemctl"_s, {u"stop"_s, unit})));
    }

    void testKeepsTheEventLoopRunning()
    {
        writeFile(fake(u"slow-brew-update"_s), "0.5");
        int ticks = 0;
        QTimer timer;
        connect(&timer, &QTimer::timeout, this, [&ticks] {
            ++ticks;
        });
        timer.start(50);

        QCOMPARE(runJob()->error(), 0);
        QVERIFY2(ticks >= 5, qPrintable(QString::number(ticks)));
    }
};

QTEST_GUILESS_MAIN(UpdateJobTest)
#include "updatejobtest.moc"
