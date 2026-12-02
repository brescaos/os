// Removing a formula: the checks updating the catalog makes, then brew
// uninstall and brew autoremove as linuxbrew, sandboxed.
#include "fakesystemtest.h"

#include "../../../../../lib/sources/brew/jobs/uninstallformulajob.h"

#include <QTimer>

using namespace Qt::StringLiterals;

class UninstallFormulaJobTest : public FakeSystemTest
{
    Q_OBJECT

public:
    UninstallFormulaJobTest()
        : FakeSystemTest(u"zum-brew-uninstall-formula"_s)
    {
    }

private:
    std::unique_ptr<Brew::UninstallFormulaJob> runJob(const std::function<void(Brew::UninstallFormulaJob *)> &whileRunning = {})
    {
        const SearchResult wget{.source = u"brew"_s, .id = u"wget"_s, .name = u"wget"_s, .version = {}, .description = {}, .shortId = {}};
        return FakeSystemTest::runJob<Brew::UninstallFormulaJob>(whileRunning, wget);
    }

private Q_SLOTS:
    void init()
    {
        setUpFakeSystem();
        // linuxbrew, its home and the fake brew, as installing it leaves them.
        addAccount();
        QVERIFY(QDir().mkpath(m_paths.prefix() + u"/bin"_s));
        QFile brew(fake(u"brew"_s));
        QVERIFY(brew.open(QIODevice::ReadOnly));
        writeFile(m_paths.brew(), brew.readAll().replace("@FAKES@", m_fakes.toUtf8()));
        QVERIFY(QFile::setPermissions(m_paths.brew(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    }

    void testRemovesItThenWhatNothingNeedsAsLinuxbrew()
    {
        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), (QStringList{call(u"getent"_s, {u"passwd"_s, u"linuxbrew"_s}), call(u"getent"_s, {u"group"_s, u"wheel"_s}),
                                       call(u"systemctl"_s, {u"start"_s, u"var-opt-linuxbrew.mount"_s}),
                                       call(u"findmnt"_s, {u"--noheadings"_s, u"--output"_s, u"OPTIONS"_s, u"--mountpoint"_s, m_paths.home()}),
                                       sandboxed(1, m_paths.brew(), {u"uninstall"_s, u"wget"_s}), call(u"brew"_s, {u"uninstall"_s, u"wget"_s}),
                                       sandboxed(2, m_paths.brew(), {u"autoremove"_s}), call(u"brew"_s, {u"autoremove"_s})}));
        QCOMPARE(m_steps, (QStringList{u"✓ Folder mounted: "_s + m_paths.home(), u"✓ wget removed"_s, u"✓ Formulae nothing needs removed"_s}));
    }

    void testFailsWithoutHomebrew()
    {
        QVERIFY(QFile::remove(m_paths.brew()));

        const auto job = runJob();
        QCOMPARE(job->errorText(), u"Homebrew isn't installed. An administrator can install it with: sudo zum source install brew"_s);
        for (const QString &call : calls()) {
            QVERIFY2(!call.startsWith(u"systemd-run"_s), qPrintable(call));
        }
    }

    void testFailsWhenBrewDoes_data()
    {
        QTest::addColumn<QString>("command");
        QTest::addColumn<QString>("error");
        QTest::addColumn<QString>("step");
        QTest::newRow("uninstall") << u"uninstall"_s << u"wget couldn't be removed."_s << u"✗ Removing wget with Homebrew..."_s;
        QTest::newRow("autoremove") << u"autoremove"_s << u"the formulae nothing needs couldn't be removed."_s
                                    << u"✗ Removing the formulae nothing needs (brew autoremove)..."_s;
    }

    void testFailsWhenBrewDoes()
    {
        QFETCH(QString, command);
        QFETCH(QString, error);
        QFETCH(QString, step);
        writeFile(fake(u"fail-brew-"_s + command));

        const auto job = runJob();
        QCOMPARE(job->errorText(), error);
        QCOMPARE(m_steps.last(), step);
    }

    void testCancellingStopsBrew()
    {
        writeFile(fake(u"slow-brew-uninstall"_s), "30");

        const auto job = runJob([](Brew::UninstallFormulaJob *job) {
            connect(job, &Brew::UninstallFormulaJob::stepStarted, job, [job](const QString &text) {
                if (text == u"Removing wget with Homebrew..."_s) {
                    // Once the fake systemd-run has written its pid.
                    QTimer::singleShot(500, job, &Brew::UninstallFormulaJob::cancel);
                }
            });
        });
        QCOMPARE(job->error(), int(KJob::KilledJobError));
        const QString unit = u"zum-brew-uninstall-formula-%1-1"_s.arg(QCoreApplication::applicationPid());
        QVERIFY(calls().contains(call(u"systemctl"_s, {u"stop"_s, unit})));
    }
};

QTEST_GUILESS_MAIN(UninstallFormulaJobTest)
#include "uninstallformulajobtest.moc"
