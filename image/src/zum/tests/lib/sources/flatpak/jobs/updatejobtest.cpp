// Updating Flatpak's catalog: flatpak update --appstream as root, in a unit
// of its own, with fakes of systemd-run, systemctl and flatpak.
#include "../../../../../lib/sources/flatpak/jobs/updatejob.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>

using namespace Qt::StringLiterals;

class UpdateJobTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_root;
    Flatpak::Paths m_paths;
    QStringList m_steps;
    QStringList m_output;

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

    QString unit() const
    {
        return u"zum-flatpak-update-%1"_s.arg(QCoreApplication::applicationPid());
    }

    // Runs the job on the fakes; returns it once it has finished.
    std::unique_ptr<Flatpak::UpdateJob> runJob(const std::function<void(Flatpak::UpdateJob *)> &whileRunning = {})
    {
        auto job = std::make_unique<Flatpak::UpdateJob>(m_paths);
        job->setAutoDelete(false);
        connect(job.get(), &Job::stepFinished, this, [this](const QString &text, bool succeeded) {
            m_steps << (succeeded ? u"✓ "_s : u"✗ "_s) + text;
        });
        connect(job.get(), &Job::output, this, [this](const QString &line) {
            m_output << line;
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
        m_output.clear();
    }

    void testUpdatesTheCatalogAsRootInAUnit()
    {
        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QString systemdRun = u"systemd-run"_s;
        for (const QString &argument : {u"--unit="_s + unit(), u"--pipe"_s, u"--wait"_s, u"--collect"_s, u"--quiet"_s,
                                        u"--property=WorkingDirectory=/"_s, u"--setenv=PATH=/usr/bin:/usr/sbin"_s,
                                        u"--setenv=LANG=C.UTF-8"_s, u"--"_s, m_paths.flatpak, u"update"_s, u"--appstream"_s,
                                        u"--system"_s, u"--noninteractive"_s}) {
            systemdRun += u'[' + argument + u']';
        }
        QCOMPARE(calls(), (QStringList{systemdRun, u"flatpak[update][--appstream][--system][--noninteractive]"_s}));
        QCOMPARE(m_steps, QStringList{u"✓ Flatpak's catalog updated"_s});
        QCOMPARE(m_output, QStringList{u"Updating appstream data for remote flathub"_s});
    }

    void testFailsWhenFlatpakDoes()
    {
        writeFile(fake(u"fail-flatpak-update"_s));

        const auto job = runJob();
        QCOMPARE(job->errorText(), u"Flatpak's catalog couldn't be updated."_s);
        QCOMPARE(m_steps, QStringList{u"✗ Updating Flatpak's catalog (flatpak update --appstream)..."_s});
    }

    void testCancellingStopsItsUnit()
    {
        writeFile(fake(u"slow-flatpak-update"_s), "30");

        const auto job = runJob([](Flatpak::UpdateJob *job) {
            // Once the fake systemd-run has written its pid.
            QTimer::singleShot(500, job, &Flatpak::UpdateJob::cancel);
        });
        QCOMPARE(job->error(), int(KJob::KilledJobError));
        QVERIFY(calls().contains(u"systemctl[stop][%1]"_s.arg(unit())));
    }

    void testKeepsTheEventLoopRunning()
    {
        writeFile(fake(u"slow-flatpak-update"_s), "0.5");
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
