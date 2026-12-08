// Removing an app: flatpak uninstall --system, then --unused, as root, each in
// a unit of its own, with fakes of systemd-run, systemctl and flatpak.
#include "../../../../../lib/sources/flatpak/jobs/uninstalljob.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>

using namespace Qt::StringLiterals;

class UninstallJobTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_root;
    Flatpak::Paths m_paths;
    QStringList m_steps;
    QList<unsigned long> m_percents;

    QString fake(const QString &name) const
    {
        return m_root->filePath(name);
    }

    void writeFile(const QString &path, const QByteArray &content = {})
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

    QStringList calls() const
    {
        QFile log(fake(u"calls.log"_s));
        if (!log.open(QIODevice::ReadOnly)) {
            return {};
        }
        return QString::fromUtf8(log.readAll()).split(u'\n', Qt::SkipEmptyParts);
    }

    QString unit(int number) const
    {
        return u"zum-flatpak-uninstall-%1-%2"_s.arg(QCoreApplication::applicationPid()).arg(number);
    }

    // The fake systemd-run's call for the number-th unit, running flatpak with arguments.
    QString systemdRun(int number, const QStringList &arguments) const
    {
        QString call = u"systemd-run"_s;
        for (const QString &argument : QStringList{u"--unit="_s + unit(number), u"--pipe"_s, u"--wait"_s, u"--collect"_s, u"--quiet"_s,
                                                   u"--property=WorkingDirectory=/"_s, u"--setenv=PATH=/usr/bin:/usr/sbin"_s,
                                                   u"--setenv=LANG=C.UTF-8"_s, u"--"_s, m_paths.flatpak}
                 + arguments) {
            call += u'[' + argument + u']';
        }
        return call;
    }

    std::unique_ptr<Flatpak::UninstallJob> runJob(const std::function<void(Flatpak::UninstallJob *)> &whileRunning = {})
    {
        const Package kate{.source = u"flatpak"_s, .id = u"org.kde.kate"_s, .name = u"Kate"_s, .version = {}, .description = {},
                                .shortId = u"kate"_s};
        auto job = std::make_unique<Flatpak::UninstallJob>(kate, m_paths);
        job->setAutoDelete(false);
        connect(job.get(), &Job::stepFinished, this, [this](const QString &text, bool succeeded) {
            m_steps << (succeeded ? u"✓ "_s : u"✗ "_s) + text;
        });
        connect(job.get(), &KJob::percentChanged, this, [this](KJob *, unsigned long percent) {
            m_percents << percent;
        });
        if (whileRunning) {
            whileRunning(job.get());
        }
        QSignalSpy result(job.get(), &KJob::result);
        job->start();
        if (!result.wait(10000)) {
            qWarning("the job didn't finish");
        }
        return job;
    }

private Q_SLOTS:
    void init()
    {
        qputenv("LANGUAGE", "en");
        // The fakes keep their state in their own folder: a copy of them.
        m_root = std::make_unique<QTemporaryDir>();
        QVERIFY(m_root->isValid());
        const QDir sources(QStringLiteral(FAKES_DIR));
        for (const QString &name : sources.entryList(QDir::Files)) {
            QVERIFY(QFile::copy(sources.filePath(name), fake(name)));
        }
        m_paths = Flatpak::Paths{
            .flatpak = fake(u"flatpak"_s),
            .systemdRun = fake(u"systemd-run"_s),
            .systemctl = fake(u"systemctl"_s),
        };
        m_steps.clear();
        m_percents.clear();
    }

    void testRemovesItThenWhatNothingUsesAsRootInUnits()
    {
        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), (QStringList{systemdRun(1, {u"uninstall"_s, u"--system"_s, u"--assumeyes"_s, u"org.kde.kate"_s}),
                                       u"flatpak[uninstall][--system][--assumeyes][org.kde.kate]"_s,
                                       systemdRun(2, {u"uninstall"_s, u"--system"_s, u"--assumeyes"_s, u"--unused"_s}),
                                       u"flatpak[uninstall][--system][--assumeyes][--unused]"_s}));
        QCOMPARE(m_steps, (QStringList{u"✓ Kate removed"_s, u"✓ Runtimes nothing uses removed"_s}));
    }

    void testFailsWhenFlatpakDoes()
    {
        writeFile(fake(u"fail-flatpak-uninstall"_s));
        writeFile(fake(u"flatpak-uninstall.out"_s), "Uninstalling 2/2…\n");

        const auto job = runJob();
        QCOMPARE(job->errorText(), u"Kate couldn't be removed."_s);
        QCOMPARE(m_steps, QStringList{u"✗ Removing Kate (org.kde.kate) with Flatpak..."_s});
        // Its operations are followed, but it never gets to half.
        QCOMPARE(m_percents, QList<unsigned long>{25});
    }

    void testFailsWhenTheRuntimesNothingUsesCantBeRemoved()
    {
        writeFile(fake(u"fail-flatpak-uninstall-unused"_s));

        const auto job = runJob();
        QCOMPARE(job->errorText(), u"the runtimes nothing uses couldn't be removed."_s);
        QCOMPARE(m_steps, (QStringList{u"✓ Kate removed"_s,
                                       u"✗ Removing the runtimes nothing uses (flatpak uninstall --unused)..."_s}));
        // The app is removed: it stays half done.
        QCOMPARE(m_percents, QList<unsigned long>{50});
    }

    void testFollowsTheOperationsStarted()
    {
        // What flatpak uninstall --system --assumeyes prints off a terminal.
        writeFile(fake(u"flatpak-uninstall.out"_s),
                  "\n"
                  "\n"
                  " 1.             org.kde.kcalc   stable  r\n"
                  " 2.             org.kde.kcalc.Locale    stable  r\n"
                  "\n"
                  "\n"
                  "Uninstalling 1/2…\n"
                  "Uninstalling 2/2…\n"
                  "Uninstall complete.\n");

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(m_percents, (QList<unsigned long>{25, 50, 75}));
    }

    void testIsHalfDoneOnceTheAppIsRemoved()
    {
        writeFile(fake(u"flatpak-uninstall.out"_s), "Nothing unused to uninstall\n");

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(m_percents, (QList<unsigned long>{50}));
    }

    void testIgnoresWhatIsntAnOperationStarting()
    {
        writeFile(fake(u"flatpak-uninstall.out"_s),
                  "Uninstalling…\nUninstalling 3/2…\nUninstalling 0/0…\nUninstall complete.\n"
                  " 1.             org.kde.kcalc   stable  r\nInstalling 2/2… 100%\n");

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(m_percents, (QList<unsigned long>{50}));
    }

    void testCancellingStopsItsUnit()
    {
        writeFile(fake(u"slow-flatpak-uninstall"_s), "30");

        const auto job = runJob([](Flatpak::UninstallJob *job) {
            // Once the fake systemd-run has written its pid.
            QTimer::singleShot(500, job, &Flatpak::UninstallJob::cancel);
        });
        QCOMPARE(job->error(), int(KJob::KilledJobError));
        QVERIFY(calls().contains(u"systemctl[stop][%1]"_s.arg(unit(1))));
    }
};

QTEST_GUILESS_MAIN(UninstallJobTest)
#include "uninstalljobtest.moc"
