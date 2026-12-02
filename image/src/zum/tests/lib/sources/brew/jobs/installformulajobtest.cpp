// Installing a formula: the checks updating the catalog makes, then brew
// install as linuxbrew, sandboxed.
#include "fakesystemtest.h"

#include "../../../../../lib/sources/brew/jobs/installformulajob.h"

#include <QTimer>

using namespace Qt::StringLiterals;

class InstallFormulaJobTest : public FakeSystemTest
{
    Q_OBJECT

public:
    InstallFormulaJobTest()
        : FakeSystemTest(u"zum-brew-install-formula"_s)
    {
    }

private:
    std::unique_ptr<Brew::InstallFormulaJob> runJob(const std::function<void(Brew::InstallFormulaJob *)> &whileRunning = {})
    {
        const SearchResult wget{.source = u"brew"_s, .id = u"wget"_s, .name = u"wget"_s, .version = {}, .description = {}, .shortId = {}};
        return FakeSystemTest::runJob<Brew::InstallFormulaJob>(whileRunning, wget);
    }

private Q_SLOTS:
    void init()
    {
        setUpFakeSystem();
        // linuxbrew, its home and the fake brew, as installing Homebrew leaves them.
        addAccount();
        QVERIFY(QDir().mkpath(m_paths.prefix() + u"/bin"_s));
        QFile brew(fake(u"brew"_s));
        QVERIFY(brew.open(QIODevice::ReadOnly));
        writeFile(m_paths.brew(), brew.readAll().replace("@FAKES@", m_fakes.toUtf8()));
        QVERIFY(QFile::setPermissions(m_paths.brew(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    }

    void testInstallsItAsLinuxbrew()
    {
        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), (QStringList{call(u"getent"_s, {u"passwd"_s, u"linuxbrew"_s}), call(u"getent"_s, {u"group"_s, u"wheel"_s}),
                                       call(u"systemctl"_s, {u"start"_s, u"var-opt-linuxbrew.mount"_s}),
                                       call(u"findmnt"_s, {u"--noheadings"_s, u"--output"_s, u"OPTIONS"_s, u"--mountpoint"_s, m_paths.home()}),
                                       sandboxed(1, m_paths.brew(), {u"install"_s, u"wget"_s}), call(u"brew"_s, {u"install"_s, u"wget"_s})}));
        QCOMPARE(m_steps, (QStringList{u"✓ Folder mounted: "_s + m_paths.home(), u"✓ wget installed"_s}));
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

    void testFailsWhenBrewDoes()
    {
        writeFile(fake(u"fail-brew-install"_s));

        const auto job = runJob();
        QCOMPARE(job->errorText(), u"wget couldn't be installed."_s);
        QCOMPARE(m_steps.last(), u"✗ Installing wget with Homebrew..."_s);
        QCOMPARE(m_output.last(), u"Warning: what brew install found"_s);
    }

    void testCancellingStopsBrew()
    {
        writeFile(fake(u"slow-brew-install"_s), "30");

        const auto job = runJob([](Brew::InstallFormulaJob *job) {
            connect(job, &Brew::InstallFormulaJob::stepStarted, job, [job](const QString &text) {
                if (text == u"Installing wget with Homebrew..."_s) {
                    // Once the fake systemd-run has written its pid.
                    QTimer::singleShot(500, job, &Brew::InstallFormulaJob::cancel);
                }
            });
        });
        QCOMPARE(job->error(), int(KJob::KilledJobError));
        const QString unit = u"zum-brew-install-formula-%1-1"_s.arg(QCoreApplication::applicationPid());
        QVERIFY(calls().contains(call(u"systemctl"_s, {u"stop"_s, unit})));
    }
};

QTEST_GUILESS_MAIN(InstallFormulaJobTest)
#include "installformulajobtest.moc"
